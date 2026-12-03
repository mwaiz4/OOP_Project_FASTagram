#include "ui/screens/ExploreScreen.h"

#include "core/Theme.h"
#include "models/Account.h"
#include "services/AppContext.h"
#include "services/PostManager.h"
#include "services/SearchEngine.h"
#include "services/UserManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"

ExploreScreen::ExploreScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), search_("Search people, posts and #tags", 60), grid_(ctx, screens),
      results_grid_(ctx, screens), clear_recent_{0.0f, 0.0f, 0.0f, 0.0f}, recent_label_y_(0.0f), posts_label_y_(0.0f), people_label_y_(0.0f), tags_label_y_(0.0f),
      seen_posts_(-1), seen_users_(-1) {}

void ExploreScreen::on_show() {
    seen_posts_ = -1;
    refresh_tags();
}

void ExploreScreen::refresh_tags() {
    chip_tags_.clear();
    tag_chips_.clear();
    for (const auto& entry : ctx_.search.top_tags(6)) {
        chip_tags_.push_back(entry.first);
        tag_chips_.emplace_back("#" + entry.first);
    }
}

void ExploreScreen::update(float seconds) {
    const Rectangle c = content();
    search_.set_bounds(Rectangle{c.x + 16.0f, c.y + 12.0f, c.width - 32.0f, 44.0f});
    search_.update(seconds);

    float chip_x = c.x + 16.0f;
    for (std::size_t i = 0; i < tag_chips_.size(); ++i) {
        Chip& chip = tag_chips_[i];
        const float width = chip.preferred_width();
        chip.set_visible(chip_x + width <= c.x + c.width - 16.0f);
        chip.set_bounds(Rectangle{chip_x, c.y + 66.0f, width, 30.0f});
        chip_x += width + 8.0f;
        chip.update(seconds);
        if (chip.clicked()) {
            screens_.open_tag(chip_tags_[i]);
        }
    }

    if (search_.submitted()) {
        ctx_.search.remember(ctx_.my_id(), search_.text());
    }
    const std::string query = search_.text();
    const bool posts_changed = ctx_.posts.revision() != seen_posts_ || ctx_.users.revision() != seen_users_;
    if (query != last_query_ || posts_changed) {
        last_query_ = query;
        seen_posts_ = ctx_.posts.revision();
        seen_users_ = ctx_.users.revision();
        if (query.empty()) {
            grid_.set_posts(ctx_.posts.explore(ctx_.my_id()));
        } else {
            results_grid_.set_posts(ctx_.search.find_posts(query, ctx_.my_id()));
        }
        if (posts_changed) {
            refresh_tags();
        }
    }

    const Rectangle area{c.x, c.y + 106.0f, c.width, c.height - 106.0f};
    scroll_.set_bounds(area);
    scroll_.update(seconds);
    scroll_.begin_input();
    float y = scroll_.content_top();
    people_.clear();
    tags_.clear();
    recent_.clear();
    if (query.empty()) {
        // Recent searches (Q3): a click searches again, x forgets one.
        const RecentSearches& recent = ctx_.search.recent(ctx_.my_id());
        if (!recent.empty()) {
            recent_label_y_ = y + 6.0f;
            clear_recent_ = Rectangle{c.x + c.width - 76.0f, y + 6.0f, 60.0f, 20.0f};
            if (Input::hover(clear_recent_)) {
                Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
            }
            if (Input::clicked(clear_recent_)) {
                ctx_.search.clear_recent(ctx_.my_id());
            }
            y += 32.0f;
            for (std::size_t i = 0; i < recent.size(); ++i) {
                const Rectangle row{c.x, y, c.width, 38.0f};
                const Rectangle remove{c.x + c.width - 44.0f, y + 5.0f, 28.0f, 28.0f};
                recent_.push_back(RecentRow{recent[i].text(), row, remove});
                y += 38.0f;
            }
            y += 8.0f;
            // Act after building the rows: removing changes the history.
            for (std::size_t i = 0; i < recent_.size(); ++i) {
                if (Input::clicked(recent_[i].remove)) {
                    ctx_.search.forget_recent(ctx_.my_id(), i);
                    break;
                }
                if (Input::hover(recent_[i].area)) {
                    Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
                }
                if (Input::clicked(recent_[i].area)) {
                    search_.set_text(recent_[i].text);
                    ctx_.search.remember(ctx_.my_id(), recent_[i].text);
                    break;
                }
            }
        }
        y += grid_.update(c.x, y, c.width, scroll_);
    } else {
        people_label_y_ = y + 6.0f;
        y += 32.0f;
        for (Account* account : ctx_.search.find_people(query, ctx_.my_id())) {
            const Rectangle row{c.x, y, c.width, 58.0f};
            people_.push_back(PersonRow{account, row});
            if (Input::hover(row)) {
                Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
            }
            if (Input::clicked(row)) {
                ctx_.search.remember(ctx_.my_id(), query);
                screens_.open_profile(account->id());
            }
            y += 58.0f;
            if (people_.size() >= 8) break;
        }
        tags_label_y_ = y + 6.0f;
        y += 32.0f;
        for (const std::string& tag : ctx_.search.find_tags(query)) {
            const Rectangle row{c.x, y, c.width, 40.0f};
            tags_.push_back(TagRow{tag, row});
            if (Input::clicked(row)) {
                ctx_.search.remember(ctx_.my_id(), query);
                screens_.open_tag(tag);
            }
            y += 40.0f;
            if (tags_.size() >= 6) break;
        }
        posts_label_y_ = y + 6.0f;
        y += 32.0f;
        y += results_grid_.update(c.x, y, c.width, scroll_);
    }
    scroll_.end_input();
    scroll_.set_content_height(y - scroll_.content_top() + 16.0f);
}

void ExploreScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    search_.draw();
    if (search_.text().empty()) {
        Icons::draw(Icon::Search, Vector2{c.x + c.width - 40.0f, c.y + 34.0f}, 20.0f, theme.text_muted);
    }
    for (const Chip& chip : tag_chips_) {
        chip.draw();
    }
    scroll_.begin_draw();
    if (search_.text().empty()) {
        if (!recent_.empty()) {
            Typography::draw("RECENT", c.x + 16.0f, recent_label_y_ + 6.0f, 12.0f, theme.text_muted, true);
            Typography::draw("Clear", clear_recent_.x + 18.0f, clear_recent_.y + 2.0f, 13.0f, theme.accent, true);
            for (const RecentRow& row : recent_) {
                if (Input::hover(row.area)) {
                    DrawRectangleRec(row.area, theme.surface_alt);
                }
                Icons::draw(Icon::Search, Vector2{row.area.x + 28.0f, row.area.y + 19.0f}, 16.0f, theme.text_muted);
                Typography::draw(row.text, row.area.x + 48.0f, row.area.y + 10.0f, 15.0f, theme.text);
                Icons::draw(Icon::Close, Vector2{row.remove.x + 14.0f, row.remove.y + 14.0f}, 14.0f, theme.text_muted);
            }
        }
        grid_.draw(scroll_);
        if (grid_.empty()) {
            Typography::draw_centered("Nothing to explore yet", Rectangle{c.x, scroll_.content_top() + 40.0f, c.width, 20.0f},
                                      16.0f, theme.text_muted);
        }
    } else {
        Typography::draw("PEOPLE", c.x + 16.0f, people_label_y_ + 6.0f, 12.0f, theme.text_muted, true);
        for (const PersonRow& row : people_) {
            if (Input::hover(row.area)) {
                DrawRectangleRec(row.area, theme.surface_alt);
            }
            Avatar::paint(ctx_.images, row.account, Vector2{row.area.x + 38.0f, row.area.y + 29.0f}, 20.0f);
            Typography::draw(row.account->display_name(), row.area.x + 70.0f, row.area.y + 10.0f, 15.0f, theme.text, true);
            Typography::draw("@" + row.account->username() + "  ·  " + row.account->badge(), row.area.x + 70.0f,
                             row.area.y + 31.0f, 13.0f, theme.text_muted);
        }
        if (people_.empty()) {
            Typography::draw("No people found", c.x + 16.0f, people_label_y_ + 28.0f, 14.0f, theme.text_muted);
        }
        Typography::draw("TAGS", c.x + 16.0f, tags_label_y_ + 6.0f, 12.0f, theme.text_muted, true);
        for (const TagRow& row : tags_) {
            if (Input::hover(row.area)) {
                DrawRectangleRec(row.area, theme.surface_alt);
            }
            Typography::draw("#" + row.tag, row.area.x + 16.0f, row.area.y + 11.0f, 15.0f, theme.accent, true);
        }
        Typography::draw("POSTS", c.x + 16.0f, posts_label_y_ + 6.0f, 12.0f, theme.text_muted, true);
        results_grid_.draw(scroll_);
    }
    scroll_.end_draw();
    scroll_.draw();
}
