#include "ui/screens/TagScreen.h"

#include "core/Theme.h"
#include "services/AppContext.h"
#include "services/SearchEngine.h"
#include "ui/Typography.h"

TagScreen::TagScreen(AppContext& ctx, ScreenManager& screens, const std::string& tag)
    : Screen(ctx, screens), tag_(tag), list_(ctx, screens) {}

std::string TagScreen::title() const { return "#" + tag_; }

void TagScreen::update(float seconds) {
    list_.set_posts(ctx_.search.posts_with_tag(tag_, ctx_.my_id()));
    const Rectangle c = content();
    scroll_.set_bounds(c);
    scroll_.update(seconds);
    scroll_.begin_input();
    const float y = scroll_.content_top() + 44.0f;
    const float height = list_.update(c.x, y, c.width, scroll_, seconds);
    scroll_.end_input();
    scroll_.set_content_height(44.0f + height + 16.0f);
}

void TagScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    scroll_.begin_draw();
    const std::string count = std::to_string(list_.size()) + (list_.size() == 1 ? " post" : " posts");
    Typography::draw(count, c.x + 16.0f, scroll_.content_top() + 14.0f, 15.0f, theme.text_muted, true);
    list_.draw(scroll_);
    scroll_.end_draw();
    scroll_.draw();
}
