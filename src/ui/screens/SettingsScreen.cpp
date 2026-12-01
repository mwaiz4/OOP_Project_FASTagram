#include "ui/screens/SettingsScreen.h"

#include "core/EventBus.h"
#include "core/Session.h"
#include "core/Theme.h"
#include "models/Account.h"
#include "services/AppContext.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Layout.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/actions/Action.h"
#include "ui/screens/ScreenManager.h"

SettingsScreen::SettingsScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), log_out_("Log out", Button::Style::Outline) {}

std::string SettingsScreen::title() const { return "Settings"; }

void SettingsScreen::update(float seconds) {
    const Rectangle c = content();
    const Account* me = ctx_.me();
    if (me == nullptr) return;
    dark_.set_on(Theme::is_dark());
    fullscreen_.set_on(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE));
    overlay_.set_on(Layout::overlay());
    private_.set_on(me->is_private());

    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    const float x = c.x + 16.0f;
    const float width = c.width - 32.0f;
    float y = scroll_.content_top() + 8.0f;
    section_y_.clear();

    section_y_.push_back(y);  // APPEARANCE
    y += 30.0f;
    dark_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 52.0f;
    section_y_.push_back(y);  // WINDOW
    y += 30.0f;
    fullscreen_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 52.0f;
    overlay_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 52.0f;
    section_y_.push_back(y);  // ACCOUNT
    y += 30.0f;
    private_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 52.0f;

    const std::size_t requests = ctx_.users.pending_requests_for(me->id()).size();
    links_ = {
        LinkRow{"Edit profile", "", {}},
        LinkRow{"Follow requests", requests > 0 ? std::to_string(requests) : "", {}},
        LinkRow{"Switch account", std::to_string(ctx_.session.open_accounts().size()) + " signed in", {}},
        LinkRow{"Study groups", "", {}},
        LinkRow{"Export profile summary", "", {}},
    };
    for (LinkRow& link : links_) {
        link.area = Rectangle{c.x, y, c.width, 48.0f};
        y += 48.0f;
    }
    y += 20.0f;
    log_out_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 64.0f;
    section_y_.push_back(y);  // ABOUT
    y += 90.0f;

    dark_.update(seconds);
    fullscreen_.update(seconds);
    overlay_.update(seconds);
    private_.update(seconds);
    log_out_.update(seconds);
    if (dark_.changed()) {
        Theme::set_dark(dark_.is_on());  // every screen follows in this frame
        AppEvent event(EventType::ThemeChanged);
        event.actor_id = me->id();
        ctx_.events.publish(event);
    }
    if (fullscreen_.changed()) screens_.fullscreen_action().run(screens_);  // same action as F11
    if (overlay_.changed()) screens_.overlay_action().run(screens_);        // same action as F1
    if (private_.changed()) {
        screens_.attempt([&]() { ctx_.users.set_private(me->id(), private_.is_on()); });
    }
    for (std::size_t i = 0; i < links_.size(); ++i) {
        if (Input::hover(links_[i].area)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (!Input::clicked(links_[i].area)) continue;
        switch (i) {
        case 0: screens_.open_edit_profile(); break;
        case 1: screens_.open_requests(); break;
        case 2: screens_.open_switcher(); break;
        case 3: screens_.open_groups(); break;
        case 4:
            screens_.attempt([&]() {
                const std::string path = ctx_.files.export_profile(ctx_.posts.profile_of(me->id(), me->id()));
                AppEvent event(EventType::ProfileExported);
                event.actor_id = me->id();
                ctx_.events.publish(event);
                screens_.alert("Summary exported", "Saved to " + path);
            });
            break;
        default: break;
        }
    }
    if (log_out_.clicked()) {
        ScreenManager* screens = &screens_;
        screens_.confirm("Log out?", "You can log back in with your username and password.", "Log out", false,
                         [screens]() { screens->log_out(); });
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top());
}

void SettingsScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    const char* sections[] = {"APPEARANCE", "WINDOW", "ACCOUNT", "ABOUT"};
    for (std::size_t i = 0; i < section_y_.size() && i < 4; ++i) {
        Typography::draw(sections[i], c.x + 16.0f, section_y_[i] + 10.0f, 12.0f, theme.text_muted, true);
    }
    const auto toggle_row = [&](const Toggle& toggle, const char* label, const char* detail) {
        const Rectangle r = toggle.bounds();
        Typography::draw(label, r.x, r.y + 4.0f, 16.0f, theme.text, true);
        Typography::draw(detail, r.x, r.y + 25.0f, 12.0f, theme.text_muted);
        toggle.draw();
    };
    toggle_row(dark_, "Dark theme", "Every screen switches at once");
    toggle_row(fullscreen_, "Full screen", "Also F11");
    toggle_row(overlay_, "Layout overlay", "Outlines every widget (also F1)");
    toggle_row(private_, "Private account", "Only approved followers see your posts");
    for (const LinkRow& link : links_) {
        if (Input::hover(link.area)) DrawRectangleRec(link.area, theme.surface_alt);
        Typography::draw(link.label, link.area.x + 16.0f, link.area.y + 14.0f, 16.0f, theme.text);
        float right = link.area.x + link.area.width - 30.0f;
        if (!link.detail.empty()) {
            const float w = Typography::measure(link.detail, 13.0f);
            Typography::draw(link.detail, right - w - 8.0f, link.area.y + 16.0f, 13.0f, theme.text_muted);
        }
        Icons::draw(Icon::ChevronRight, Vector2{right + 8.0f, link.area.y + 24.0f}, 16.0f, theme.text_muted);
    }
    log_out_.draw();
    if (section_y_.size() >= 4) {
        const float y = section_y_[3] + 32.0f;
        Typography::draw("FASTagram 1.0  ·  OOP semester project", c.x + 16.0f, y, 14.0f, theme.text, true);
        Typography::draw("Shortcuts: Esc back, Ctrl+N new post, F11 full screen, F1 layout overlay", c.x + 16.0f, y + 22.0f,
                         12.0f, theme.text_muted);
        Typography::draw("Artwork and icons are drawn in code; see CREDITS.txt", c.x + 16.0f, y + 40.0f, 12.0f,
                         theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
