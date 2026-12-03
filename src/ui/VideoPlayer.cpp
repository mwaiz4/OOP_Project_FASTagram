#include "ui/VideoPlayer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

VideoPlayer* VideoPlayer::sound_owner_ = nullptr;

VideoPlayer::VideoPlayer()
    : camera_(false), want_sound_(false), owner_(0), idle_frames_(0), clock_(0.0), paused_(false), muted_(false),
      sound_on_(false), active_(false), texture_{}, stream_{} {}

VideoPlayer::~VideoPlayer() { stop(); }

void VideoPlayer::play_file(const std::string& path, bool with_sound, int owner) {
    stop();
    path_ = path;
    camera_ = false;
    want_sound_ = with_sound;
    owner_ = owner;
    active_ = true;
    source_.open_file(path, with_sound, true);  // feeds loop, as on phones
}

void VideoPlayer::start_camera() {
    stop();
    path_.clear();
    camera_ = true;
    want_sound_ = false;
    owner_ = 0;
    active_ = true;
    source_.open_camera();
}

void VideoPlayer::stop() {
    stop_sound();
    source_.close();
    if (texture_.id != 0) {
        UnloadTexture(texture_);
        texture_ = Texture2D{};
    }
    frame_ = VideoFrame();
    path_.clear();
    owner_ = 0;
    idle_frames_ = 0;
    clock_ = 0.0;
    paused_ = false;
    active_ = false;
}

void VideoPlayer::keep_alive() { idle_frames_ = 0; }
int VideoPlayer::owner() const { return owner_; }
bool VideoPlayer::active() const { return active_; }
bool VideoPlayer::opening() const { return active_ && source_.state() == MediaSource::State::Opening; }
bool VideoPlayer::failed() const { return active_ && source_.state() == MediaSource::State::Failed; }
std::string VideoPlayer::error() const { return source_.error(); }
bool VideoPlayer::has_frame() const { return texture_.id != 0; }
const std::string& VideoPlayer::path() const { return path_; }
bool VideoPlayer::paused() const { return paused_; }
bool VideoPlayer::muted() const { return muted_; }
bool VideoPlayer::has_sound() const { return sound_on_; }
double VideoPlayer::duration() const { return source_.duration(); }

void VideoPlayer::toggle_pause() {
    paused_ = !paused_;
    if (sound_on_) {
        if (paused_) {
            PauseAudioStream(stream_);
        } else {
            ResumeAudioStream(stream_);
        }
    }
}

void VideoPlayer::set_muted(bool muted) {
    muted_ = muted;
    if (sound_on_) {
        SetAudioStreamVolume(stream_, muted_ ? 0.0f : 1.0f);
    }
}

float VideoPlayer::progress() const {
    const double length = source_.duration();
    if (length <= 0.0) {
        return 0.0f;
    }
    return static_cast<float>(std::fmod(clock_, length) / length);
}

void VideoPlayer::feed_sound(void* buffer, unsigned int frames) {
    // Runs on raylib's audio thread. stop_sound() unloads the stream (which
    // waits for this call to finish) before the owner changes.
    if (sound_owner_ != nullptr) {
        sound_owner_->source_.read_sound(static_cast<std::int16_t*>(buffer), static_cast<int>(frames));
    } else {
        std::memset(buffer, 0, frames * sizeof(std::int16_t));  // never reached while a stream exists
    }
}

void VideoPlayer::start_sound() {
    // Only one player plays sound at a time, and only with an audio device.
    if (sound_on_ || !want_sound_ || !source_.has_sound() || sound_owner_ != nullptr || !IsAudioDeviceReady()) {
        return;
    }
    stream_ = LoadAudioStream(static_cast<unsigned int>(source_.sample_rate()), 16,
                              static_cast<unsigned int>(source_.channels()));
    if (!IsAudioStreamValid(stream_)) {
        return;
    }
    sound_owner_ = this;
    sound_on_ = true;
    SetAudioStreamCallback(stream_, &VideoPlayer::feed_sound);
    SetAudioStreamVolume(stream_, muted_ ? 0.0f : 1.0f);
    PlayAudioStream(stream_);
    if (paused_) {
        PauseAudioStream(stream_);
    }
}

void VideoPlayer::stop_sound() {
    if (!sound_on_) {
        return;
    }
    StopAudioStream(stream_);
    UnloadAudioStream(stream_);
    stream_ = AudioStream{};
    sound_on_ = false;
    if (sound_owner_ == this) {
        sound_owner_ = nullptr;
    }
}

void VideoPlayer::update(float seconds) {
    if (!active_) {
        return;
    }
    if (owner_ != 0 && ++idle_frames_ > 3) {
        stop();  // nobody is showing it any more
        return;
    }
    if (source_.state() != MediaSource::State::Ready) {
        return;
    }
    start_sound();
    if (!paused_ || camera_) {
        clock_ += static_cast<double>(seconds);
    }
    if (paused_ && !camera_) {
        return;
    }
    if (!source_.take_frame(clock_, frame_)) {
        return;
    }
    if (texture_.id != 0 && (texture_.width != frame_.width || texture_.height != frame_.height)) {
        UnloadTexture(texture_);
        texture_ = Texture2D{};
    }
    if (texture_.id == 0) {
        Image image{};
        image.data = frame_.rgba.data();
        image.width = frame_.width;
        image.height = frame_.height;
        image.mipmaps = 1;
        image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        texture_ = LoadTextureFromImage(image);  // copies the pixels
        SetTextureFilter(texture_, TEXTURE_FILTER_BILINEAR);
    } else {
        UpdateTexture(texture_, frame_.rgba.data());
    }
}

void VideoPlayer::draw_cover(Rectangle area, bool mirrored) const {
    if (texture_.id == 0) {
        return;
    }
    const float tw = static_cast<float>(texture_.width);
    const float th = static_cast<float>(texture_.height);
    // The largest part of the picture with the area's shape, from the middle.
    const float scale = std::min(tw / area.width, th / area.height);
    const float sw = area.width * scale;
    const float sh = area.height * scale;
    Rectangle source{(tw - sw) / 2.0f, (th - sh) / 2.0f, sw, sh};
    if (mirrored) {
        source.width = -source.width;  // a selfie camera shows a mirror image
    }
    DrawTexturePro(texture_, source, area, Vector2{0.0f, 0.0f}, 0.0f, WHITE);
}

Picture VideoPlayer::snapshot(bool mirrored) const {
    if (frame_.width <= 0 || frame_.rgba.empty()) {
        return Picture();
    }
    Picture picture(frame_.width, frame_.height, frame_.rgba.data());
    if (mirrored) {
        for (int y = 0; y < picture.height(); ++y) {
            for (int x = 0; x < picture.width() / 2; ++x) {
                unsigned char* a = picture.pixel(x, y);
                unsigned char* b = picture.pixel(picture.width() - 1 - x, y);
                for (int i = 0; i < 4; ++i) {
                    std::swap(a[i], b[i]);
                }
            }
        }
    }
    return picture;
}
