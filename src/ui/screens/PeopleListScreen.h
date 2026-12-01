#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <string>
#include <vector>

// Which list a PeopleListScreen shows (R3, X5). One class, several instances.
enum class PeopleMode { Followers, Following, Members };

class Account;

// The followers list, the following list and a group's member list (R3, X5,
// X6): one class, used for every list of people, each with a search box.
class PeopleListScreen : public Screen {
public:
    // id is an account Id for Followers/Following and a group Id for Members.
    PeopleListScreen(AppContext& ctx, ScreenManager& screens, int id, PeopleMode mode);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct Row {
        Account* account;
        Rectangle area;
        Rectangle action;
        std::string action_label;
        std::string role;
        Rectangle remove;
    };

    std::vector<Account*> people() const;

    int id_;
    PeopleMode mode_;
    TextBox filter_;
    TextBox add_box_;
    Button add_;
    ScrollView scroll_;
    std::vector<Row> rows_;
};
