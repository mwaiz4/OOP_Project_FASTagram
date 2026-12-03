#include "ui/views/VideoPostCard.h"

#include "core/Theme.h"
#include "models/VideoPost.h"
#include "services/AppContext.h"
#include "services/ImageStore.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/VideoPlayer.h"
#include "ui/screens/ScreenManager.h"

VideoPostCard::VideoPostCard(AppContext& ctx, ScreenManager& screens, VideoPost& post)
    : PostCard(ctx, screens, post), video_(post), sound_(Icon::Speaker, "Sound") {
    sound_.set_color(WHITE);
}

float VideoPostCard::body_height(float width) const { return width; }

bool VideoPostCard::playing_here() const {
    // The player is shared; it is this card's while it carries this post's Id.
    return screens_.video().owner() == video_.id();
}

void VideoPostCard::update_body(Rectangle body, float seconds) {
    VideoPlayer& player = screens_.video();
    const bool mine = playing_here();
    if (mine) {
        player.keep_alive();  // still on screen
    }
    sound_.set_visible(mine && player.has_sound());
    sound_.set_icon(player.muted() ? Icon::SpeakerOff : Icon::Speaker);
    sound_.set_bounds(Rectangle{body.x + body.width - 48.0f, body.y + body.height - 52.0f, 40.0f, 40.0f});
    sound_.update(seconds);
    if (sound_.clicked()) {
        player.set_muted(!player.muted());
        return;
    }
    if (Input::hover(body)) {
        Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
    }
    if (Input::clicked(body)) {
        if (mine) {
            player.toggle_pause();
        } else {
            player.play_file(ctx_.images.path_of(video_.video()), true, video_.id());
        }
    }
    if (mine && player.failed()) {
        const std::string message = player.error();
        player.stop();
        screens_.toast(message);
    }
}

void VideoPostCard::draw_body(Rectangle body) const {
    const VideoPlayer& player = screens_.video();
    const bool mine = playing_here();
    if (mine && player.has_frame()) {
        player.draw_cover(body);
    } else {
        Paint::picture(ctx_.images, video_.poster(), body);
    }
    const Vector2 middle{body.x + body.width / 2.0f, body.y + body.height / 2.0f};
    if (!mine || player.paused()) {
        DrawCircleV(middle, 34.0f, Fade(BLACK, 0.45f));
        Icons::draw(Icon::Play, Vector2{middle.x + 4.0f, middle.y}, 34.0f, WHITE);
    } else if (player.opening() || !player.has_frame()) {
        DrawCircleV(middle, 34.0f, Fade(BLACK, 0.45f));
        const float angle = static_cast<float>(GetTime()) * 360.0f;
        DrawRing(middle, 14.0f, 18.0f, angle, angle + 270.0f, 24, WHITE);
    }
    Paint::pill(video_.length_label(), body.x + 12.0f, body.y + 12.0f, 12.0f, Fade(BLACK, 0.5f), WHITE);
    if (mine) {
        if (sound_.visible()) {
            const Rectangle b = sound_.bounds();
            DrawCircleV(Vector2{b.x + 20.0f, b.y + 20.0f}, 16.0f, Fade(BLACK, 0.5f));
            sound_.draw();
        }
        DrawRectangleRec(Rectangle{body.x, body.y + body.height - 3.0f, body.width, 3.0f}, Fade(WHITE, 0.3f));
        DrawRectangleRec(Rectangle{body.x, body.y + body.height - 3.0f, body.width * player.progress(), 3.0f},
                         Theme::get().accent);
    }
}

void VideoPostCard::draw_tile(Rectangle tile) const {
    Paint::picture(ctx_.images, video_.poster(), tile);
    Icons::draw(Icon::Play, Vector2{tile.x + tile.width - 16.0f, tile.y + 16.0f}, 16.0f, WHITE);
}
