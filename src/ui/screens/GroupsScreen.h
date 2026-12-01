#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <vector>

class Group;

// My study groups and the societies on campus (X5, X6), with a form to
// create a new private study group.
class GroupsScreen : public Screen {
public:
    GroupsScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct Row {
        Group* group;
        Rectangle area;
    };

    TextBox name_;
    TextBox description_;
    Button create_;
    ScrollView scroll_;
    std::vector<Row> groups_;
    std::vector<Row> societies_;
    float groups_label_y_;
    float societies_label_y_;
};
