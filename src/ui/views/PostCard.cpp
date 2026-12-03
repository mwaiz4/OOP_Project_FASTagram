#include "ui/views/PostCard.h"
#include "core/Array.h"

#include "core/AppError.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "models/CarouselPost.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/Post.h"
#include "models/TextPost.h"
#include "models/VideoPost.h"
#include "services/AppContext.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "models/Report.h"
#include "services/ReportQueue.h"
#include "ui/screens/ScreenManager.h"
#include "ui/views/CarouselPostCard.h"
#include "ui/views/LostFoundPostCard.h"
#include "ui/views/NoticePostCard.h"
#include "ui/views/PhotoPostCard.h"
#include "ui/views/PollPostCard.h"
#include "ui/views/TextPostCard.h"
#include "ui/views/VideoPostCard.h"

#include <stdexcept>

PostCard::PostCard(AppContext& ctx, ScreenManager& screens, Post& post)
    : ctx_(ctx), screens_(screens), post_(post), pop_(0.0f), avatar_(ctx.images),
      like_button_(Icon::Heart, "Like"), comment_button_(Icon::Comment, "Comments"),
      menu_button_(Icon::Dots, "More"), save_button_(Icon::Bookmark, "Save"), name_rect_{0, 0, 0, 0}, last_width_(0.0f),
      in_detail_(false) {}

PostCard::~PostCard() = default;

int PostCard::post_id() const { return post_.id(); }
Post& PostCard::post() const { return post_; }
void PostCard::set_in_detail(bool in_detail) { in_detail_ = in_detail; }
bool PostCard::shows_caption() const { return true; }
bool PostCard::double_click_likes() const { return false; }
void PostCard::update_body(Rectangle, float) {}

float PostCard::height(float width) {
    last_width_ = width;
    float caption = 0.0f;
    if (shows_caption() && !post_.caption().empty()) {
        const Account* author = ctx_.users.find(post_.author_id());
        const std::string name = author != nullptr ? author->username() : "deleted";
        caption_.set(name + " " + post_.caption(), 15.0f, width - 32.0f, true);
        caption = caption_.height() + 4.0f;
    }
    return kHeader + body_height(width) + kActions + caption + 14.0f;
}

Rectangle PostCard::header_rect(Rectangle area) const {
    return Rectangle{area.x, area.y, area.width, kHeader};
}

Rectangle PostCard::body_rect(Rectangle area) const {
    return Rectangle{area.x, area.y + kHeader, area.width, body_height(area.width)};
}

void PostCard::like() {
    screens_.attempt([this]() {
        if (ctx_.posts.toggle_like(post_.id(), ctx_.my_id())) {
            pop_ = 0.35f;  // the heart pops
        }
    });
}

void PostCard::open_menu() {
    const Account* me = ctx_.me();
    if (me == nullptr) {
        return;
    }
    // The menu outlives this card (the card may be rebuilt before a choice is
    // made), so the callbacks capture Ids and long-lived objects only.
    Array<std::pair<std::string, std::function<void()>>> options;
    const int post_id = post_.id();
    ScreenManager* screens = &screens_;
    AppContext* ctx = &ctx_;
    if (post_.author_id() == me->id()) {
        const std::string current = post_.caption();
        options.emplace_back("Edit caption", [screens, ctx, post_id, current]() {
            screens->prompt("Edit caption", current, 280, [screens, ctx, post_id](const std::string& text) {
                if (screens->attempt([&]() { ctx->posts.edit_caption(post_id, ctx->my_id(), text); })) {
                    screens->toast("Caption saved");
                }
            });
        });
    }
    if (me->can_delete_post(post_.author_id())) {  // asked from the account (P5)
        options.emplace_back("Delete post", [screens, ctx, post_id]() {
            screens->confirm("Delete this post?", "You can undo for five seconds.", "Delete", true,
                             [screens, ctx, post_id]() {
                                 if (screens->attempt([&]() { ctx->posts.delete_post(post_id, ctx->my_id()); })) {
                                     screens->toast_with_undo("Post deleted",
                                                              [ctx]() { ctx->posts.undo_delete(); });
                                 }
                             });
        });
    }
    if (post_.author_id() != me->id()) {
        const int author = post_.author_id();
        options.emplace_back("View profile", [screens, author]() { screens->open_profile(author); });
        if (post_.group_id() == 0 && !ctx_.reports.has_reported(post_id, me->id())) {
            // Report (I5): the reason is chosen, the queue decides the rest.
            options.emplace_back("Report post", [screens, ctx, post_id]() {
                Array<std::pair<std::string, std::function<void()>>> reasons;
                for (Report::Reason reason : {Report::Reason::Spam, Report::Reason::Harassment,
                                              Report::Reason::Inappropriate, Report::Reason::Other}) {
                    reasons.emplace_back(Report::reason_label(reason), [screens, ctx, post_id, reason]() {
                        if (screens->attempt([&]() { ctx->reports.report(post_id, ctx->my_id(), reason); })) {
                            screens->toast("Thanks. An Admin will review this post.");
                        }
                    });
                }
                screens->choices("Why are you reporting this post?", reasons);
            });
        }
    }
    screens_.choices("Post", options);
}

void PostCard::handle_link(const LinkText& text) {
    if (!text.link_clicked()) {
        return;
    }
    screens_.follow_link(text.clicked_link());
}

void PostCard::update(Rectangle area, float seconds) {
    if (pop_ > 0.0f) {
        pop_ -= seconds;
    }
    const Account* author = ctx_.users.find(post_.author_id());
    const Rectangle header = header_rect(area);
    avatar_.set_account(author);
    avatar_.set_bounds(Rectangle{header.x + 16.0f, header.y + 11.0f, 36.0f, 36.0f});
    avatar_.update(seconds);
    const std::string name = author != nullptr ? author->display_name() : "Deleted user";
    name_rect_ = Rectangle{header.x + 62.0f, header.y + 10.0f, Typography::measure(name, 15.0f, true), 20.0f};
    if (avatar_.clicked() || Input::clicked(name_rect_)) {
        screens_.open_profile(post_.author_id());
    }
    if (Input::hover(name_rect_)) {
        Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
    }
    menu_button_.set_bounds(Rectangle{header.x + header.width - 48.0f, header.y + 9.0f, 40.0f, 40.0f});
    menu_button_.update(seconds);
    if (menu_button_.clicked()) {
        open_menu();
    }
    // The rest of the header (time, kind) opens the post with its comments.
    if (!in_detail_ && Input::clicked(header)) {
        screens_.open_post(post_.id());
    }

    const Rectangle body = body_rect(area);
    update_body(body, seconds);
    if (double_click_likes() && Input::double_clicked(body)) {
        if (!post_.is_liked_by(ctx_.my_id())) {
            like();
        } else {
            pop_ = 0.35f;
        }
    }

    const float actions_y = body.y + body.height;
    like_button_.set_bounds(Rectangle{area.x + 8.0f, actions_y + 2.0f, 40.0f, 40.0f});
    like_button_.update(seconds);
    if (like_button_.clicked()) {
        like();
    }
    comment_button_.set_bounds(Rectangle{area.x + 92.0f, actions_y + 2.0f, 40.0f, 40.0f});
    comment_button_.update(seconds);
    if (comment_button_.clicked() && !in_detail_) {
        screens_.open_post(post_.id());
    }
    // Save to the collection (P8); a group post is never saved.
    save_button_.set_visible(post_.group_id() == 0);
    save_button_.set_bounds(Rectangle{area.x + area.width - 48.0f, actions_y + 2.0f, 40.0f, 40.0f});
    save_button_.update(seconds);
    if (save_button_.clicked()) {
        screens_.attempt([this]() {
            const bool saved = ctx_.posts.toggle_save(post_.id(), ctx_.my_id());
            screens_.toast(saved ? "Saved to your collection" : "Removed from your collection");
        });
    }
    save_button_.set_filled(ctx_.posts.is_saved(post_.id(), ctx_.my_id()));

    if (shows_caption() && caption_.height() > 0.0f) {
        caption_.set_position(area.x + 16.0f, actions_y + kActions);
        caption_.update(seconds);
        handle_link(caption_);
    }
}

void PostCard::draw(Rectangle area) const {
    const Theme& theme = Theme::get();
    const Account* author = ctx_.users.find(post_.author_id());

    // Header: avatar, name, badge, time and kind.
    avatar_.draw();
    const std::string name = author != nullptr ? author->display_name() : "Deleted user";
    Typography::draw(name, area.x + 62.0f, area.y + 10.0f, 15.0f, theme.text, true);
    if (author != nullptr) {
        const float badge_x = area.x + 70.0f + name_rect_.width;
        Paint::pill(author->badge(), badge_x, area.y + 10.0f, 11.0f, theme.surface_alt, theme.text_muted);
    }
    Typography::draw(post_.created().label() + "  ·  " + post_.kind_label(), area.x + 62.0f, area.y + 32.0f,
                     13.0f, theme.text_muted);
    menu_button_.draw();

    const Rectangle body = body_rect(area);
    draw_body(body);

    // Actions: the heart toggles and pops (I1).
    const float actions_y = body.y + body.height;
    const bool liked = post_.is_liked_by(ctx_.my_id());
    const Vector2 heart{area.x + 28.0f, actions_y + 22.0f};
    if (like_button_.hovered()) {
        DrawCircleV(heart, 20.0f, theme.surface_alt);
    }
    const float scale = pop_ > 0.0f ? 1.0f + pop_ * 1.2f : 1.0f;
    Icons::draw(Icon::Heart, heart, 24.0f * scale, liked ? theme.like : theme.text, liked);
    Typography::draw(std::to_string(post_.like_count()), area.x + 52.0f, actions_y + 13.0f, 15.0f, theme.text, true);
    comment_button_.draw();
    Typography::draw(std::to_string(post_.comment_count()), area.x + 136.0f, actions_y + 13.0f, 15.0f, theme.text,
                     true);
    save_button_.draw();

    if (shows_caption() && caption_.height() > 0.0f) {
        caption_.draw();
    }
    Paint::divider(area.x, area.x + area.width, area.y + area.height - 1.0f);
}

void PostCard::draw_tile_label(Rectangle tile, const std::string& text) const {
    const Theme& theme = Theme::get();
    Typography::draw_wrapped(Typography::ellipsize(text, 13.0f, (tile.width - 16.0f) * 3.0f), tile.x + 8.0f,
                             tile.y + 8.0f, tile.width - 16.0f, 13.0f, theme.text);
}

PostCard* PostCard::create(AppContext& ctx, ScreenManager& screens, Post& post) {
    switch (post.type()) {
    case PostType::Photo: return new PhotoPostCard(ctx, screens, static_cast<PhotoPost&>(post));
    case PostType::Text: return new TextPostCard(ctx, screens, static_cast<TextPost&>(post));
    case PostType::Carousel: return new CarouselPostCard(ctx, screens, static_cast<CarouselPost&>(post));
    case PostType::Poll: return new PollPostCard(ctx, screens, static_cast<PollPost&>(post));
    case PostType::Notice: return new NoticePostCard(ctx, screens, static_cast<NoticePost&>(post));
    case PostType::LostFound: return new LostFoundPostCard(ctx, screens, static_cast<LostFoundPost&>(post));
    case PostType::Video: return new VideoPostCard(ctx, screens, static_cast<VideoPost&>(post));
    }
    throw std::logic_error("No card for this kind of post");
}
