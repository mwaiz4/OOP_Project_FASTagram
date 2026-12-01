#include "ui/screens/CampusBoardScreen.h"

#include "core/Theme.h"
#include "models/Account.h"
#include "services/AppContext.h"
#include "services/PostManager.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

CampusBoardScreen::CampusBoardScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), tab_(0), new_("", Button::Style::Outline), list_(ctx, screens) {
    tabs_.emplace_back("Notices");
    tabs_.emplace_back("Lost & Found");
    new_.set_font_size(14.0f);
}

std::string CampusBoardScreen::title() const { return "Campus board"; }

void CampusBoardScreen::update(float seconds) {
    const Rectangle c = content();
    float x = c.x + 16.0f;
    for (std::size_t i = 0; i < tabs_.size(); ++i) {
        tabs_[i].set_selected(static_cast<int>(i) == tab_);
        tabs_[i].set_bounds(Rectangle{x, c.y + 12.0f, tabs_[i].preferred_width(), 32.0f});
        x += tabs_[i].preferred_width() + 8.0f;
        tabs_[i].update(seconds);
        if (tabs_[i].clicked()) {
            tab_ = static_cast<int>(i);
            scroll_.scroll_to_top();
        }
    }
    const Account* me = ctx_.me();
    const bool notices = tab_ == 0;
    new_.set_visible(!notices || (me != nullptr && me->can_post_notice()));
    new_.set_label(notices ? "+ Notice" : "+ Report item");
    new_.set_bounds(Rectangle{c.x + c.width - 136.0f, c.y + 10.0f, 120.0f, 36.0f});
    new_.update(seconds);
    if (new_.clicked()) {
        screens_.open_new_post(notices ? PostType::Notice : PostType::LostFound);
    }

    list_.set_posts(notices ? ctx_.posts.notices(ctx_.my_id()) : ctx_.posts.lost_and_found(ctx_.my_id()));
    scroll_.set_bounds(Rectangle{c.x, c.y + 56.0f, c.width, c.height - 56.0f});
    scroll_.update(seconds);
    scroll_.begin_input();
    const float height = list_.update(c.x, scroll_.content_top(), c.width, scroll_, seconds);
    scroll_.end_input();
    scroll_.set_content_height(height + 16.0f);
}

void CampusBoardScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    for (const Chip& chip : tabs_) {
        chip.draw();
    }
    new_.draw();
    scroll_.begin_draw();
    list_.draw(scroll_);
    if (list_.empty()) {
        Typography::draw_centered(tab_ == 0 ? "No notices yet" : "Nothing lost or found",
                                  Rectangle{c.x, scroll_.content_top() + 30.0f, c.width, 20.0f}, 15.0f, theme.text_muted);
    }
    scroll_.end_draw();
    scroll_.draw();
}
