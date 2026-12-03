#pragma once

#include "core/Picture.h"
#include "platform/MediaSource.h"
#include "raylib.h"

#include <string>

// Shows a MediaSource on screen: it takes due frames each update, copies them
// to one GPU texture, keeps the playback clock and plays the sound through a
// raylib audio stream. Used for video posts in the feed (one shared player,
// so only one video plays at a time) and for the camera and video previews
// on the New post screen.
//
// The player owns its texture, audio stream and MediaSource and releases them
// in stop() and the destructor; it cannot be copied.
class VideoPlayer {
public:
    VideoPlayer();
    ~VideoPlayer();
    VideoPlayer(const VideoPlayer&) = delete;
    VideoPlayer& operator=(const VideoPlayer&) = delete;

    // `owner` is any id the caller recognises (a post Id); 0 = none.
    void play_file(const std::string& path, bool with_sound, int owner = 0);
    void start_camera();
    void stop();

    // The shared feed player stops by itself when its owner stops calling
    // keep_alive() (the card scrolled away or the screen changed).
    void keep_alive();
    int owner() const;

    bool active() const;   // opening or playing
    bool opening() const;
    bool failed() const;
    std::string error() const;
    bool has_frame() const;
    const std::string& path() const;

    void toggle_pause();
    bool paused() const;
    void set_muted(bool muted);
    bool muted() const;
    bool has_sound() const;

    double duration() const;
    float progress() const;  // 0..1 through the current loop

    void update(float seconds);

    // Fills `area`, cropping the middle of the picture (as feeds do).
    void draw_cover(Rectangle area, bool mirrored = false) const;
    // A copy of the frame on screen (camera capture, poster).
    Picture snapshot(bool mirrored = false) const;

private:
    static void feed_sound(void* buffer, unsigned int frames);
    static VideoPlayer* sound_owner_;  // the one player whose sound is playing

    void start_sound();
    void stop_sound();

    MediaSource source_;
    std::string path_;
    bool camera_;
    bool want_sound_;
    int owner_;
    int idle_frames_;
    double clock_;
    bool paused_;
    bool muted_;
    bool sound_on_;
    bool active_;
    Texture2D texture_;
    AudioStream stream_;
    VideoFrame frame_;  // the frame on screen
};
