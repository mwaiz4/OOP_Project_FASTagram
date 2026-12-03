#pragma once

#include "core/Array.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

// One decoded video frame: RGBA pixels, top row first.
struct VideoFrame {
    int width = 0;
    int height = 0;
    double time = 0.0;  // seconds since playback started (keeps rising when a video loops)
    Array<unsigned char> rgba;
};

// Reads frames from a video file or from the computer's camera, using Windows
// Media Foundation (the system's own decoders, so MP4, MOV, WMV and the
// camera all work without extra libraries).
//
// Decoding runs on a worker thread that this object owns, so opening a camera
// or decoding a large video never freezes the window. The worker fills a short
// queue of frames (and, for files, a buffer of sound); the program takes from
// them each frame. The destructor stops and joins the thread, so a
// MediaSource can never outlive the data it writes to. It cannot be copied.
class MediaSource {
public:
    enum class State { Opening, Ready, Failed };

    // Starts and stops Media Foundation. Call once each, on the main thread.
    static bool startup();
    static void shutdown();

    MediaSource();
    ~MediaSource();
    MediaSource(const MediaSource&) = delete;
    MediaSource& operator=(const MediaSource&) = delete;

    // Both return at once; state() turns Ready or Failed a moment later.
    void open_file(const std::string& path, bool with_sound, bool loop);
    void open_camera();
    void close();

    State state() const;
    std::string error() const;  // why it failed, in plain words

    // Known once Ready.
    int width() const;
    int height() const;
    double duration() const;    // seconds; 0 for the camera
    bool has_sound() const;
    int sample_rate() const;
    int channels() const;
    bool ended() const;         // a file that does not loop has played to the end

    // Files: moves `out` to the newest frame due at `time` (seconds). Returns
    // false when no new frame is due. Camera: the newest frame, if any.
    bool take_frame(double time, VideoFrame& out);

    // Fills `out` with up to `frames` sound frames (16-bit, interleaved);
    // pads with silence. Safe to call from the audio thread.
    void read_sound(std::int16_t* out, int frames);

private:
    static constexpr std::size_t kQueue = 6;          // decoded frames waiting
    static constexpr double kSoundAhead = 1.0;        // seconds of sound buffered

    void run(std::string path, bool camera, bool with_sound, bool loop);
    void fail(const std::string& message);
    bool keep_going();  // false once close() was called

    std::thread worker_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::atomic<bool> stop_;

    State state_;
    std::string error_;
    int width_;
    int height_;
    double duration_;
    bool has_sound_;
    int sample_rate_;
    int channels_;
    bool ended_;

    Array<VideoFrame> frames_;           // oldest first
    Array<std::int16_t> sound_;          // ring buffer
    std::size_t sound_read_;
    std::size_t sound_count_;
    bool camera_;  // set before the worker starts; read-only while it runs
};
