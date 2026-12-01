#pragma once

#include "services/SearchResult.h"
#include "ui/screens/Screen.h"
#include "ui/views/PostGrid.h"
#include "ui/widgets/Chip.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <string>
#include <vector>

class Account;

// 03 · Explore (F2, Q1, Q2). Public posts in a three-column grid; typing in
// the search box shows people, tags and posts instead. All matching is done
// by the SearchEngine; this screen only asks and shows.
class ExploreScreen : public Screen {
public:
    ExploreScreen(AppContext& ctx, ScreenManager& screens);

    void on_show() override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct PersonRow {
        Account* account;
        Rectangle area;
    };
    struct TagRow {
        std::string tag;
        Rectangle area;
    };

    void refresh_tags();

    TextBox search_;
    std::vector<Chip> tag_chips_;
    std::vector<std::string> chip_tags_;
    ScrollView scroll_;
    PostGrid grid_;
    PostGrid results_grid_;
    std::vector<PersonRow> people_;
    std::vector<TagRow> tags_;
    std::string last_query_;
    float posts_label_y_;
    float people_label_y_;
    float tags_label_y_;
    int seen_posts_;
    int seen_users_;
};
