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
#include "services/NetworkLink.h"
#include "services/ReportQueue.h"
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
    desktop_.set_on(screens_.desktop_alerts().enabled());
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
    desktop_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 52.0f;
    section_y_.push_back(y);  // ACCOUNT
    y += 30.0f;
    private_.set_bounds(Rectangle{x, y, width, 44.0f});
    y += 52.0f;

    const std::size_t requests = ctx_.users.pending_requests_for(me->id()).size();
    ScreenManager* screens = &screens_;
    AppContext* ctx = &ctx_;
    links_.clear();
    links_.push_back(LinkRow{"Edit profile", "", [screens]() { screens->open_edit_profile(); }, {}});
    links_.push_back(LinkRow{"Follow requests", requests > 0 ? std::to_string(requests) : "",
                             [screens]() { screens->open_requests(); }, {}});
    links_.push_back(LinkRow{"Switch account", std::to_string(ctx_.session.open_accounts().size()) + " signed in",
                             [screens]() { screens->open_switcher(); }, {}});
    links_.push_back(LinkRow{"Study groups", "", [screens]() { screens->open_groups(); }, {}});
    links_.push_back(LinkRow{"Connect computers", ctx_.network.state() == NetworkLink::State::Connected ? "Connected" : "",
                             [screens]() { screens->open_network(); }, {}});
    if (me->can_review_reports()) {  // the account answers, not a type check (A3, I5)
        const std::size_t open = ctx_.reports.open_count();
        links_.push_back(LinkRow{"Reported posts", open > 0 ? std::to_string(open) : "",
                                 [screens]() { screens->open_reports(); }, {}});
    }
    const int my_id = me->id();
    links_.push_back(LinkRow{"Export profile summary", "", [screens, ctx, my_id]() {
                                 screens->attempt([&]() {
                                     const std::string path =
                                         ctx->files.export_profile(ctx->posts.profile_of(my_id, my_id));
                                     AppEvent event(EventType::ProfileExported);
                                     event.actor_id = my_id;
                                     ctx->events.publish(event);
                                     screens->alert("Summary exported", "Saved to " + path);
                                 });
                             }, {}});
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
    desktop_.update(seconds);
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
    if (desktop_.changed()) screens_.desktop_alerts().set_enabled(desktop_.is_on());
    if (private_.changed()) {
        screens_.attempt([&]() { ctx_.users.set_private(me->id(), private_.is_on()); });
    }
    for (const LinkRow& link : links_) {
        if (Input::hover(link.area)) Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        if (Input::clicked(link.area)) {
            link.open();
            break;
        }
    }
    if (log_out_.clicked()) {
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
    toggle_row(desktop_, "Desktop notifications", "Shown by Windows while FASTagram is in the background");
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
