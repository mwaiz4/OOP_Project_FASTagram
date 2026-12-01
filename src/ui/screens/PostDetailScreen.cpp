#include "ui/screens/PostDetailScreen.h"

#include "core/Theme.h"
#include "models/Account.h"
#include "models/Comment.h"
#include "models/Post.h"
#include "services/AppContext.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/views/PostCard.h"
#include "ui/views/PostCardFactory.h"
#include "ui/widgets/Avatar.h"

#include <algorithm>

namespace {
constexpr float kIndent = 30.0f;
constexpr float kInputBar = 64.0f;
} // namespace

PostDetailScreen::PostDetailScreen(AppContext& ctx, ScreenManager& screens, int post_id)
    : Screen(ctx, screens), post_id_(post_id), post_(nullptr), input_("Add a comment...", 300),
      send_(Icon::Send, "Send"), cancel_reply_(Icon::Close, "Stop replying"), replying_to_(0),
      comments_label_y_(0.0f) {
    input_.set_on_submit([this]() { send(); });
}

PostDetailScreen::~PostDetailScreen() = default;

std::string PostDetailScreen::title() const { return "Post"; }

void PostDetailScreen::send() {
    const std::string text = input_.text();
    if (text.empty()) {
        return;
    }
    if (screens_.attempt([&]() { ctx_.posts.add_comment(post_id_, ctx_.my_id(), text, replying_to_); })) {
        input_.clear();
        replying_to_ = 0;
        scroll_.scroll_to_bottom();
    }
}

void PostDetailScreen::add_rows(const std::vector<Comment*>& comments, int depth, float& y, float width,
                                float seconds) {
    const Account* me = ctx_.me();
    for (Comment* comment : comments) {
        if (!ctx_.posts.comment_visible(*post_, *comment, ctx_.my_id())) {
            continue;  // restricted or blocked
        }
        const float indent = 16.0f + kIndent * static_cast<float>(std::min(depth, 4));
        const float text_x = indent + 40.0f;
        LinkText& text = texts_[comment->id()];
        text.set(comment->text(), 15.0f, width - text_x - 16.0f);
        const float height = 26.0f + text.height() + 30.0f;
        Row row{comment, depth, Rectangle{0, y, width, height}, {}, {}, {}, {}, {}, false};
        const float left = content().x;
        row.area.x = left;
        text.set_position(left + text_x, y + 30.0f);
        text.update(seconds);
        if (text.link_clicked()) {
            const TextParser::Token& token = text.clicked_link();
            if (token.kind == TextParser::Token::Kind::Hashtag) {
                screens_.open_tag(token.value);
            } else {
                screens_.open_profile_by_username(token.value);
            }
        }

        const Account* author = ctx_.users.find(comment->author_id());
        const std::string name = author != nullptr ? author->display_name() : "Deleted user";
        row.name = Rectangle{left + text_x, y + 8.0f, Typography::measure(name, 14.0f, true), 18.0f};
        const float actions_y = y + 30.0f + text.height() + 4.0f;
        row.like = Rectangle{left + text_x, actions_y, 56.0f, 22.0f};
        row.reply = Rectangle{left + text_x + 64.0f, actions_y, 46.0f, 22.0f};
        row.can_delete = me != nullptr && me->can_delete_comment(comment->author_id(), post_->author_id());
        row.remove = row.can_delete ? Rectangle{left + text_x + 118.0f, actions_y, 54.0f, 22.0f} : Rectangle{};
        const float toggle_x = left + text_x + (row.can_delete ? 180.0f : 118.0f);
        row.toggle = comment->replies().empty() ? Rectangle{} : Rectangle{toggle_x, actions_y, 120.0f, 22.0f};

        for (const Rectangle& r : {row.name, row.like, row.reply, row.remove, row.toggle}) {
            if (r.width > 0.0f && Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        if (Input::clicked(row.name)) {
            screens_.open_profile(comment->author_id());
        } else if (Input::clicked(row.like)) {
            screens_.attempt([&]() { ctx_.posts.toggle_comment_like(post_id_, comment->id(), ctx_.my_id()); });
        } else if (Input::clicked(row.reply)) {
            replying_to_ = comment->id();
            input_.focus();
        } else if (row.can_delete && Input::clicked(row.remove)) {
            const int comment_id = comment->id();
            const int post_id = post_id_;
            AppContext* ctx = &ctx_;
            ScreenManager* screens = &screens_;
            screens_.confirm("Delete comment?", "Its replies will be deleted too.", "Delete", true,
                             [ctx, screens, post_id, comment_id]() {
                                 screens->attempt([&]() { ctx->posts.delete_comment(post_id, comment_id, ctx->my_id()); });
                             });
        } else if (row.toggle.width > 0.0f && Input::clicked(row.toggle)) {
            comment->set_collapsed(!comment->is_collapsed());
            ctx_.posts.mark_changed();
        }
        rows_.push_back(row);
        y += height;
        if (!comment->is_collapsed()) {
            add_rows(comment->replies(), depth + 1, y, width, seconds);  // the same code at every level
        }
    }
}

void PostDetailScreen::update(float seconds) {
    post_ = ctx_.posts.find(post_id_);
    if (post_ == nullptr) {
        screens_.back();  // the post was deleted
        return;
    }
    if (!card_ || &card_->post() != post_) {
        card_.reset(PostCardFactory::create(ctx_, screens_, *post_));
        card_->set_in_detail(true);
    }
    if (replying_to_ != 0 && post_->find_comment(replying_to_) == nullptr) {
        replying_to_ = 0;
    }

    const Rectangle c = content();
    scroll_.set_bounds(Rectangle{c.x, c.y, c.width, c.height - kInputBar});
    scroll_.update(seconds);
    scroll_.begin_input();
    float y = scroll_.content_top();
    const Rectangle card_area{c.x, y, c.width, card_->height(c.width)};
    card_->update(card_area, seconds);
    y += card_area.height;
    comments_label_y_ = y + 12.0f;
    y += 44.0f;
    rows_.clear();
    if (ctx_.posts.find(post_id_) == post_) {  // the card may have deleted the post
        add_rows(post_->comments(), 0, y, c.width, seconds);
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + 24.0f);

    const float bar_y = c.y + c.height - kInputBar;
    input_.set_placeholder(replying_to_ != 0 ? "Write a reply..." : "Add a comment...");
    input_.set_bounds(Rectangle{c.x + 16.0f, bar_y + 10.0f, c.width - 76.0f, 44.0f});
    send_.set_bounds(Rectangle{c.x + c.width - 54.0f, bar_y + 12.0f, 40.0f, 40.0f});
    cancel_reply_.set_visible(replying_to_ != 0);
    cancel_reply_.set_bounds(Rectangle{c.x + c.width - 44.0f, bar_y - 30.0f, 28.0f, 28.0f});
    input_.update(seconds);
    send_.update(seconds);
    cancel_reply_.update(seconds);
    if (send_.clicked()) {
        send();
    }
    if (cancel_reply_.clicked()) {
        replying_to_ = 0;
    }
}

void PostDetailScreen::draw() const {
    if (post_ == nullptr || !card_) {
        return;
    }
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    const float card_y = scroll_.content_top();
    card_->draw(Rectangle{c.x, card_y, c.width, comments_label_y_ - 12.0f - card_y});
    Typography::draw("Comments  ·  " + std::to_string(post_->comment_count()), c.x + 16.0f, comments_label_y_, 16.0f,
                     theme.text, true);
    for (const Row& row : rows_) {
        if (!scroll_.is_visible(row.area.y, row.area.height)) {
            continue;
        }
        const Comment& comment = *row.comment;
        const float indent = 16.0f + kIndent * static_cast<float>(std::min(row.depth, 4));
        if (row.depth > 0) {
            DrawLineEx(Vector2{c.x + indent - 12.0f, row.area.y + 4.0f},
                       Vector2{c.x + indent - 12.0f, row.area.y + row.area.height - 4.0f}, 2.0f, theme.border);
        }
        const Account* author = ctx_.users.find(comment.author_id());
        Avatar::paint(ctx_.images, author, Vector2{c.x + indent + 16.0f, row.area.y + 24.0f}, 16.0f);
        const std::string name = author != nullptr ? author->display_name() : "Deleted user";
        Typography::draw(name, row.name.x, row.name.y, 14.0f, theme.text, true);
        Typography::draw(comment.created().label(), row.name.x + row.name.width + 8.0f, row.name.y + 1.0f, 12.0f,
                         theme.text_muted);
        texts_.at(comment.id()).draw();

        const bool liked = comment.is_liked_by(ctx_.my_id());
        Icons::draw(Icon::Heart, Vector2{row.like.x + 9.0f, row.like.y + 11.0f}, 16.0f,
                    liked ? theme.like : theme.text_muted, liked);
        Typography::draw(std::to_string(comment.like_count()), row.like.x + 22.0f, row.like.y + 3.0f, 13.0f,
                         theme.text_muted, true);
        Typography::draw("Reply", row.reply.x, row.reply.y + 3.0f, 13.0f,
                         replying_to_ == comment.id() ? theme.accent : theme.text_muted, true);
        if (row.can_delete) {
            Typography::draw("Delete", row.remove.x, row.remove.y + 3.0f, 13.0f, theme.danger, true);
        }
        if (row.toggle.width > 0.0f) {
            const int count = comment.thread_size() - 1;
            const std::string label = comment.is_collapsed() ? "View replies (" + std::to_string(count) + ")"
                                                             : "Hide replies";
            Typography::draw(label, row.toggle.x, row.toggle.y + 3.0f, 13.0f, theme.accent, true);
        }
    }
    if (rows_.empty()) {
        Typography::draw("No comments yet. Start the conversation!", c.x + 16.0f, comments_label_y_ + 36.0f, 14.0f,
                         theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();

    const float bar_y = c.y + c.height - kInputBar;
    DrawRectangleRec(Rectangle{c.x, bar_y, c.width, kInputBar}, theme.surface);
    Paint::divider(c.x, c.x + c.width, bar_y);
    if (replying_to_ != 0) {
        if (const Comment* target = post_->find_comment(replying_to_)) {
            const Rectangle banner{c.x, bar_y - 34.0f, c.width, 34.0f};
            DrawRectangleRec(banner, theme.surface_alt);
            Typography::draw("Replying to " + ctx_.users.name_of(target->author_id()), c.x + 16.0f, banner.y + 9.0f, 14.0f,
                             theme.text_muted, true);
            cancel_reply_.draw();
        }
    }
    input_.draw();
    send_.draw();
}
