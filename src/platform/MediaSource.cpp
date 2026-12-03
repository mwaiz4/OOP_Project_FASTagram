#include "platform/MediaSource.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <utility>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfreadwrite.h>

namespace {

// Releases a COM pointer at the end of a scope.
template <typename T>
class Com {
public:
    Com() = default;
    ~Com() { reset(); }
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    T** out() { reset(); return &pointer_; }
    T* operator->() const { return pointer_; }
    T* get() const { return pointer_; }
    explicit operator bool() const { return pointer_ != nullptr; }
    void reset() {
        if (pointer_ != nullptr) {
            pointer_->Release();
            pointer_ = nullptr;
        }
    }

private:
    T* pointer_ = nullptr;
};

std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return std::wstring();
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &wide[0], length);
    return wide;
}

const DWORD kVideo = static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);
const DWORD kAudio = static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM);

// The picture's size and the part of it that is really shown (decoders may
// pad 1080 lines to 1088, and the aperture says which lines are real).
struct Geometry {
    UINT32 width = 0;
    UINT32 height = 0;
    UINT32 x = 0;
    UINT32 y = 0;
    UINT32 shown_width = 0;
    UINT32 shown_height = 0;
    LONG stride = 0;
};

bool read_geometry(IMFSourceReader* reader, Geometry& g) {
    Com<IMFMediaType> type;
    if (FAILED(reader->GetCurrentMediaType(kVideo, type.out())) ||
        FAILED(MFGetAttributeSize(type.get(), MF_MT_FRAME_SIZE, &g.width, &g.height)) || g.width == 0 ||
        g.height == 0) {
        return false;
    }
    g.x = 0;
    g.y = 0;
    g.shown_width = g.width;
    g.shown_height = g.height;
    MFVideoArea area{};
    if (SUCCEEDED(type->GetBlob(MF_MT_MINIMUM_DISPLAY_APERTURE, reinterpret_cast<UINT8*>(&area), sizeof(area),
                                nullptr))) {
        const UINT32 ax = static_cast<UINT32>(std::max<LONG>(0, area.OffsetX.value));
        const UINT32 ay = static_cast<UINT32>(std::max<LONG>(0, area.OffsetY.value));
        const UINT32 aw = static_cast<UINT32>(std::max<LONG>(0, area.Area.cx));
        const UINT32 ah = static_cast<UINT32>(std::max<LONG>(0, area.Area.cy));
        if (aw > 0 && ah > 0 && ax + aw <= g.width && ay + ah <= g.height) {
            g.x = ax;
            g.y = ay;
            g.shown_width = aw;
            g.shown_height = ah;
        }
    }
    UINT32 stride = 0;
    g.stride = SUCCEEDED(type->GetUINT32(MF_MT_DEFAULT_STRIDE, &stride)) ? static_cast<LONG>(static_cast<INT32>(stride))
                                                                          : static_cast<LONG>(g.width * 4);
    return true;
}

// Cameras offer many formats; the largest picture up to 1920x1080 is used.
void choose_camera_format(IMFSourceReader* reader) {
    Com<IMFMediaType> best;
    UINT64 best_area = 0;
    for (DWORD i = 0;; ++i) {
        IMFMediaType* type = nullptr;
        if (FAILED(reader->GetNativeMediaType(kVideo, i, &type))) {
            break;
        }
        UINT32 w = 0;
        UINT32 h = 0;
        MFGetAttributeSize(type, MF_MT_FRAME_SIZE, &w, &h);
        const UINT64 area = static_cast<UINT64>(w) * h;
        if (w <= 1920 && h <= 1080 && area > best_area) {
            best_area = area;
            if (IMFMediaType** slot = best.out()) {
                *slot = type;
                type = nullptr;
            }
        }
        if (type != nullptr) {
            type->Release();
        }
    }
    if (best) {
        reader->SetCurrentMediaType(kVideo, nullptr, best.get());
    }
}

// Copies one decoded BGRA picture into RGBA, top row first.
void copy_picture(IMFSample* sample, const Geometry& g, VideoFrame& frame) {
    Com<IMFMediaBuffer> buffer;
    if (FAILED(sample->GetBufferByIndex(0, buffer.out()))) {
        return;
    }
    BYTE* scan0 = nullptr;
    LONG pitch = 0;
    Com<IMF2DBuffer> buffer2d;
    bool locked_2d = false;
    BYTE* raw = nullptr;
    if (SUCCEEDED(buffer->QueryInterface(IID_PPV_ARGS(buffer2d.out()))) &&
        SUCCEEDED(buffer2d->Lock2D(&scan0, &pitch))) {
        locked_2d = true;
    } else {
        DWORD length = 0;
        if (FAILED(buffer->Lock(&raw, nullptr, &length))) {
            return;
        }
        pitch = g.stride;
        scan0 = pitch >= 0 ? raw : raw + static_cast<std::size_t>(-pitch) * (g.height - 1);
    }
    frame.width = static_cast<int>(g.shown_width);
    frame.height = static_cast<int>(g.shown_height);
    frame.rgba.resize(static_cast<std::size_t>(frame.width) * frame.height * 4);
    unsigned char* out = frame.rgba.data();
    for (UINT32 row = 0; row < g.shown_height; ++row) {
        const BYTE* in = scan0 + static_cast<std::ptrdiff_t>(pitch) * static_cast<std::ptrdiff_t>(row + g.y) +
                         static_cast<std::ptrdiff_t>(g.x) * 4;
        for (UINT32 col = 0; col < g.shown_width; ++col) {
            out[0] = in[2];
            out[1] = in[1];
            out[2] = in[0];
            out[3] = 255;
            out += 4;
            in += 4;
        }
    }
    if (locked_2d) {
        buffer2d->Unlock2D();
    } else {
        buffer->Unlock();
    }
}

bool is_video_stream(IMFSourceReader* reader, DWORD index) {
    Com<IMFMediaType> type;
    GUID major{};
    return SUCCEEDED(reader->GetCurrentMediaType(index, type.out())) &&
           SUCCEEDED(type->GetGUID(MF_MT_MAJOR_TYPE, &major)) && major == MFMediaType_Video;
}

} // namespace

namespace {
bool started = false;
} // namespace

bool MediaSource::startup() {
    started = SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_FULL));
    return started;
}

void MediaSource::shutdown() {
    if (started) {
        MFShutdown();
        started = false;
    }
}

#else  // not Windows: no camera or video support

bool MediaSource::startup() { return false; }
void MediaSource::shutdown() {}

#endif

MediaSource::MediaSource()
    : stop_(false), state_(State::Failed), error_("Nothing opened"), width_(0), height_(0), duration_(0.0),
      has_sound_(false), sample_rate_(0), channels_(0), ended_(false), sound_read_(0), sound_count_(0),
      camera_(false) {}

MediaSource::~MediaSource() { close(); }

void MediaSource::open_file(const std::string& path, bool with_sound, bool loop) {
    close();
    state_ = State::Opening;
    camera_ = false;
    worker_ = std::thread(&MediaSource::run, this, path, false, with_sound, loop);
}

void MediaSource::open_camera() {
    close();
    state_ = State::Opening;
    camera_ = true;
    worker_ = std::thread(&MediaSource::run, this, std::string(), true, false, false);
}

void MediaSource::close() {
    stop_ = true;
    wake_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
    stop_ = false;
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = State::Failed;
    error_ = "Nothing opened";
    width_ = height_ = 0;
    duration_ = 0.0;
    has_sound_ = false;
    sample_rate_ = channels_ = 0;
    ended_ = false;
    frames_.clear();
    sound_.clear();
    sound_read_ = sound_count_ = 0;
}

MediaSource::State MediaSource::state() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return state_;
}

std::string MediaSource::error() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return error_;
}

int MediaSource::width() const { std::lock_guard<std::mutex> lock(mutex_); return width_; }
int MediaSource::height() const { std::lock_guard<std::mutex> lock(mutex_); return height_; }
double MediaSource::duration() const { std::lock_guard<std::mutex> lock(mutex_); return duration_; }
bool MediaSource::has_sound() const { std::lock_guard<std::mutex> lock(mutex_); return has_sound_; }
int MediaSource::sample_rate() const { std::lock_guard<std::mutex> lock(mutex_); return sample_rate_; }
int MediaSource::channels() const { std::lock_guard<std::mutex> lock(mutex_); return channels_; }
bool MediaSource::ended() const { std::lock_guard<std::mutex> lock(mutex_); return ended_ && frames_.empty(); }

bool MediaSource::take_frame(double time, VideoFrame& out) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (frames_.empty()) {
        return false;
    }
    std::size_t due = frames_.size();
    if (camera_) {
        due = frames_.size() - 1;  // the camera: always the newest
    } else {
        for (std::size_t i = 0; i < frames_.size() && frames_[i].time <= time; ++i) {
            due = i;
        }
        if (due == frames_.size()) {
            return false;  // the next frame is not due yet
        }
    }
    out = std::move(frames_[due]);
    frames_.erase(frames_.begin(), frames_.begin() + due + 1);
    wake_.notify_all();
    return true;
}

void MediaSource::read_sound(std::int16_t* out, int frames) {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::size_t wanted = static_cast<std::size_t>(frames) * static_cast<std::size_t>(std::max(1, channels_));
    const std::size_t take = std::min(wanted, sound_count_);
    for (std::size_t i = 0; i < take; ++i) {
        out[i] = sound_[sound_read_];
        sound_read_ = (sound_read_ + 1) % sound_.size();
    }
    sound_count_ -= take;
    std::fill(out + take, out + wanted, static_cast<std::int16_t>(0));
    if (take > 0) {
        wake_.notify_all();
    }
}

void MediaSource::fail(const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = State::Failed;
    error_ = message;
}

bool MediaSource::keep_going() { return !stop_; }

void MediaSource::run(std::string path, bool camera, bool with_sound, bool loop) {
#ifdef _WIN32
    const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    {
        Com<IMFAttributes> settings;
        Com<IMFSourceReader> reader;
        Com<IMFMediaSource> device;
        MFCreateAttributes(settings.out(), 2);
        // The reader converts whatever the decoder gives into plain RGB.
        settings->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);

        if (camera) {
            Com<IMFAttributes> query;
            MFCreateAttributes(query.out(), 1);
            query->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);
            IMFActivate** devices = nullptr;
            UINT32 count = 0;
            if (FAILED(MFEnumDeviceSources(query.get(), &devices, &count)) || count == 0) {
                fail("No camera was found on this computer");
            } else if (FAILED(devices[0]->ActivateObject(IID_PPV_ARGS(device.out())))) {
                fail("The camera could not be started. It may be in use by another app, or blocked in "
                     "Windows Settings > Privacy > Camera");
            }
            for (UINT32 i = 0; i < count; ++i) {
                devices[i]->Release();
            }
            CoTaskMemFree(devices);
            if (device && FAILED(MFCreateSourceReaderFromMediaSource(device.get(), settings.get(), reader.out()))) {
                fail("The camera could not be read");
            }
            if (reader) {
                choose_camera_format(reader.get());
            }
        } else if (FAILED(MFCreateSourceReaderFromURL(widen(path).c_str(), settings.get(), reader.out()))) {
            fail("This video could not be opened. Try an MP4 (H.264) file");
        }

        Geometry geometry;
        if (reader) {
            reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
            reader->SetStreamSelection(kVideo, TRUE);
            Com<IMFMediaType> rgb;
            MFCreateMediaType(rgb.out());
            rgb->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
            rgb->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
            if (FAILED(reader->SetCurrentMediaType(kVideo, nullptr, rgb.get())) ||
                !read_geometry(reader.get(), geometry)) {
                fail(camera ? "The camera's picture format is not supported"
                            : "This file has no video picture that Windows can decode");
                reader.reset();
            }
        }

        bool sound = false;
        UINT32 rate = 0;
        UINT32 channels = 0;
        if (reader && with_sound && SUCCEEDED(reader->SetStreamSelection(kAudio, TRUE))) {
            Com<IMFMediaType> pcm;
            MFCreateMediaType(pcm.out());
            pcm->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
            pcm->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
            pcm->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
            Com<IMFMediaType> actual;
            if (SUCCEEDED(reader->SetCurrentMediaType(kAudio, nullptr, pcm.get())) &&
                SUCCEEDED(reader->GetCurrentMediaType(kAudio, actual.out())) &&
                SUCCEEDED(actual->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate)) &&
                SUCCEEDED(actual->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels)) && rate > 0 && channels > 0 &&
                channels <= 2) {
                sound = true;
            } else {
                reader->SetStreamSelection(kAudio, FALSE);
            }
        }

        if (reader) {
            double duration = 0.0;
            PROPVARIANT value;
            PropVariantInit(&value);
            if (!camera && SUCCEEDED(reader->GetPresentationAttribute(static_cast<DWORD>(MF_SOURCE_READER_MEDIASOURCE),
                                                                      MF_PD_DURATION, &value))) {
                duration = static_cast<double>(value.uhVal.QuadPart) / 1e7;
            }
            PropVariantClear(&value);
            std::lock_guard<std::mutex> lock(mutex_);
            width_ = static_cast<int>(geometry.shown_width);
            height_ = static_cast<int>(geometry.shown_height);
            duration_ = duration;
            has_sound_ = sound;
            sample_rate_ = static_cast<int>(rate);
            channels_ = static_cast<int>(channels);
            sound_.resize(sound ? static_cast<std::size_t>(rate) * channels * 2 : 0);  // two seconds
            state_ = State::Ready;
        }

        const std::size_t sound_ahead =
            static_cast<std::size_t>(kSoundAhead * static_cast<double>(rate) * static_cast<double>(channels));
        double offset = 0.0;     // added to times after each loop
        double last_time = 0.0;
        bool video_done = false;
        bool sound_done = !sound;
        while (reader && keep_going()) {
            if (!camera) {
                // Decode ahead only as far as the queues allow.
                std::unique_lock<std::mutex> lock(mutex_);
                wake_.wait_for(lock, std::chrono::milliseconds(100), [&]() {
                    if (stop_) return true;
                    const bool need = frames_.size() < kQueue || (sound && sound_count_ < sound_ahead);
                    const bool full = frames_.size() >= kQueue * 4 || (sound && sound_count_ >= sound_.size() * 3 / 4);
                    return need && !full;
                });
                if (stop_) break;
                const bool need = frames_.size() < kQueue || (sound && sound_count_ < sound_ahead);
                const bool full = frames_.size() >= kQueue * 4 || (sound && sound_count_ >= sound_.size() * 3 / 4);
                if (!need || full) continue;
            }

            DWORD stream = 0;
            DWORD flags = 0;
            LONGLONG stamp = 0;
            Com<IMFSample> sample;
            if (FAILED(reader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_ANY_STREAM), 0, &stream, &flags, &stamp,
                                          sample.out())) ||
                (flags & MF_SOURCE_READERF_ERROR) != 0) {
                fail(camera ? "The camera stopped sending pictures" : "The video could not be decoded");
                break;
            }
            if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0) {
                read_geometry(reader.get(), geometry);
            }
            const bool video = is_video_stream(reader.get(), stream);
            if (sample) {
                const double time = static_cast<double>(stamp) / 1e7 + offset;
                if (video) {
                    VideoFrame frame;
                    frame.time = time;
                    copy_picture(sample.get(), geometry, frame);
                    last_time = std::max(last_time, time);
                    if (frame.width > 0) {
                        std::lock_guard<std::mutex> lock(mutex_);
                        if (camera) {
                            frames_.clear();
                        }
                        width_ = frame.width;
                        height_ = frame.height;
                        frames_.push_back(std::move(frame));
                    }
                } else {
                    Com<IMFMediaBuffer> buffer;
                    BYTE* bytes = nullptr;
                    DWORD length = 0;
                    if (SUCCEEDED(sample->ConvertToContiguousBuffer(buffer.out())) &&
                        SUCCEEDED(buffer->Lock(&bytes, nullptr, &length))) {
                        const std::size_t count = length / 2;
                        std::lock_guard<std::mutex> lock(mutex_);
                        const auto* samples = reinterpret_cast<const std::int16_t*>(bytes);
                        for (std::size_t i = 0; i < count && !sound_.empty(); ++i) {
                            if (sound_count_ == sound_.size()) {  // full: the oldest is dropped
                                sound_read_ = (sound_read_ + 1) % sound_.size();
                                --sound_count_;
                            }
                            sound_[(sound_read_ + sound_count_) % sound_.size()] = samples[i];
                            ++sound_count_;
                        }
                        buffer->Unlock();
                    }
                }
            }
            if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0) {
                (video ? video_done : sound_done) = true;
            }
            if (!camera && video_done && sound_done) {
                if (!loop) {
                    std::unique_lock<std::mutex> lock(mutex_);
                    ended_ = true;
                    wake_.wait(lock, [this]() { return stop_.load(); });
                    break;
                }
                // Back to the start; times keep rising so the player's clock never jumps back.
                PROPVARIANT start;
                PropVariantInit(&start);
                start.vt = VT_I8;
                start.hVal.QuadPart = 0;
                const GUID time_format{};  // GUID_NULL: 100-nanosecond units
                reader->SetCurrentPosition(time_format, start);
                PropVariantClear(&start);
                double length = 0.0;
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    length = duration_;
                }
                offset = std::max(length + offset, last_time + 1.0 / 30.0);
                video_done = false;
                sound_done = !sound;
            }
        }
        reader.reset();
        if (device) {
            device->Shutdown();
        }
    }
    if (com) {
        CoUninitialize();
    }
#else
    (void)path;
    (void)with_sound;
    (void)loop;
    fail(camera ? "The camera works on Windows only" : "Video works on Windows only");
#endif
}
