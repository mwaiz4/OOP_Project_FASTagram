#pragma once

#include "ui/screens/Screen.h"
#include "ui/views/PostGrid.h"
#include "ui/widgets/Chip.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <string>
#include "core/Array.h"

class Account;

// 03 · Explore (F2, Q1, Q2, Q3). Public posts in a three-column grid; typing
// in the search box shows people, tags and posts instead. All matching is done
// by the SearchEngine; this screen only asks and shows. With the box empty it
// lists the person's recent searches, which the SearchEngine keeps bounded.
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
    struct RecentRow {
        std::string text;
        Rectangle area;
        Rectangle remove;  // the small x
    };

    void refresh_tags();

    TextBox search_;
    Array<Chip> tag_chips_;
    Array<std::string> chip_tags_;
    ScrollView scroll_;
    PostGrid grid_;
    PostGrid results_grid_;
    Array<PersonRow> people_;
    Array<TagRow> tags_;
    Array<RecentRow> recent_;
    Rectangle clear_recent_;
    float recent_label_y_;
    std::string last_query_;
    float posts_label_y_;
    float people_label_y_;
    float tags_label_y_;
    int seen_posts_;
    int seen_users_;
};
