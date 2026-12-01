#include "ui/screens/EditProfileScreen.h"

#include "core/Picture.h"
#include "core/Session.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "services/AppContext.h"
#include "services/ImageStore.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

EditProfileScreen::EditProfileScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), name_("Display name", 40), bio_("Bio", 150), save_("Save"),
      delete_("Delete account", Button::Style::Danger), private_y_(0.0f), avatars_y_(0.0f) {
    bio_.set_multiline(true);
    bio_.set_show_counter(true);
    if (const Account* me = ctx_.me()) {
        name_.set_text(me->display_name());
        bio_.set_text(me->bio());
        private_.set_on(me->is_private());
        avatar_ = me->avatar();
    }
    choices_ = ctx_.images.list("avatars");
    choices_.insert(choices_.begin(), "");  // initials
}

std::string EditProfileScreen::title() const { return "Edit profile"; }

void EditProfileScreen::import_avatar(const std::string& path) {
    screens_.attempt([&]() {
        const Picture picture = ctx_.images.load_picture(path);
        const Picture round = picture.cropped_square(0.5f).limited_to(256).circle_masked();
        avatar_ = ctx_.images.save_picture(round, "avatars", "user_" + std::to_string(ctx_.my_id()));
        choices_.push_back(avatar_);
    });
}

void EditProfileScreen::save() {
    const int id = ctx_.my_id();
    if (screens_.attempt([&]() {
            ctx_.users.edit_profile(id, name_.text(), bio_.text(), avatar_);
            ctx_.users.set_private(id, private_.is_on());
        })) {
        screens_.toast("Profile saved");
        screens_.back();
    }
}

void EditProfileScreen::delete_account() {
    AppContext* ctx = &ctx_;
    ScreenManager* screens = &screens_;
    screens_.confirm("Delete your account?",
                     "Your posts, comments, chats, follows and memberships are removed for good. This cannot be undone.",
                     "Delete", true, [ctx, screens]() {
                         const int id = ctx->my_id();
                         if (screens->attempt([&]() { ctx->users.delete_account(id); })) {
                             ctx->session.forget(id);
                             if (ctx->session.is_logged_in()) {
                                 screens->show_main();
                             } else {
                                 screens->show_login();
                             }
                             screens->toast("Account deleted");
                         }
                     });
}

void EditProfileScreen::update(float seconds) {
    if (IsFileDropped()) {
        FilePathList files = LoadDroppedFiles();
        if (files.count > 0) {
            import_avatar(files.paths[0]);
        }
        UnloadDroppedFiles(files);
    }
    const Rectangle c = content();
    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    const float x = c.x + 16.0f;
    const float width = c.width - 32.0f;
    float y = scroll_.content_top() + 120.0f;
    avatars_y_ = y;
    choice_rects_.clear();
    for (std::size_t i = 0; i < choices_.size(); ++i) {
        const Rectangle r{x + static_cast<float>(i % 7) * 60.0f, y + static_cast<float>(i / 7) * 60.0f, 52.0f, 52.0f};
        choice_rects_.push_back(r);
        if (Input::hover(r)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (Input::clicked(r)) avatar_ = choices_[i];
    }
    y += static_cast<float>((choices_.size() + 6) / 7) * 60.0f + 32.0f;
    name_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 72.0f;  // room for the BIO label above the box
    bio_.set_bounds(Rectangle{x, y, width, 96.0f});
    y += 112.0f;
    private_y_ = y;
    private_.set_bounds(Rectangle{x, y, width, 40.0f});
    y += 56.0f;
    save_.set_bounds(Rectangle{x, y, width, 46.0f});
    y += 70.0f;
    delete_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 64.0f;
    name_.update(seconds);
    bio_.update(seconds);
    private_.update(seconds);
    save_.update(seconds);
    delete_.update(seconds);
    if (save_.clicked()) save();
    if (delete_.clicked()) delete_account();
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top());
}

void EditProfileScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    const Account* me = ctx_.me();
    if (me == nullptr) {
        return;
    }
    scroll_.begin_draw();
    const float top = scroll_.content_top();
    // Preview with the chosen picture (or initials).
    const Vector2 center{c.x + c.width / 2.0f, top + 52.0f};
    const Texture2D* texture = avatar_.empty() ? nullptr : ctx_.images.texture(avatar_);
    if (texture != nullptr) {
        DrawTexturePro(*texture, Rectangle{0, 0, static_cast<float>(texture->width), static_cast<float>(texture->height)},
                       Rectangle{center.x - 40.0f, center.y - 40.0f, 80.0f, 80.0f}, Vector2{0, 0}, 0.0f, WHITE);
    } else {
        DrawCircleV(center, 40.0f, Paint::tint_for(me->id()));
        Typography::draw_centered(me->display_name().substr(0, 1), Rectangle{center.x - 40, center.y - 40, 80, 80}, 34.0f,
                                  WHITE, true);
    }
    Typography::draw("AVATAR  ·  pick one, or drop a picture on the window", c.x + 16.0f, avatars_y_ - 24.0f, 12.0f,
                     theme.text_muted, true);
    for (std::size_t i = 0; i < choices_.size(); ++i) {
        const Rectangle r = choice_rects_[i];
        const Vector2 middle{r.x + 26.0f, r.y + 26.0f};
        if (choices_[i].empty()) {
            DrawCircleV(middle, 24.0f, Paint::tint_for(me->id()));
            Typography::draw_centered("Aa", r, 15.0f, WHITE, true);
        } else {
            Paint::picture(ctx_.images, choices_[i], Rectangle{r.x + 2, r.y + 2, 48, 48});
        }
        if (choices_[i] == avatar_) {
            DrawRing(middle, 25.0f, 28.0f, 0.0f, 360.0f, 36, theme.accent);
        }
    }
    Typography::draw("NAME", c.x + 16.0f, name_.bounds().y - 18.0f, 12.0f, theme.text_muted, true);
    name_.draw();
    Typography::draw("BIO", c.x + 16.0f, bio_.bounds().y - 18.0f, 12.0f, theme.text_muted, true);
    bio_.draw();
    Typography::draw("Private account", c.x + 16.0f, private_y_ + 4.0f, 16.0f, theme.text, true);
    Typography::draw("Only approved followers see your posts", c.x + 16.0f, private_y_ + 24.0f, 12.0f, theme.text_muted);
    private_.draw();
    save_.draw();
    delete_.draw();
    scroll_.end_draw();
    scroll_.draw();
}
