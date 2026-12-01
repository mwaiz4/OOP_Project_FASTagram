#pragma once

#include "ui/screens/Screen.h"
#include "ui/views/PostList.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <vector>

// A private study group with its own feed (X6). What a person may do here
// (post, remove posts, add members) is asked from their GroupRole, never
// from who they are.
class GroupScreen : public Screen {
public:
    GroupScreen(AppContext& ctx, ScreenManager& screens, int group_id);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    int group_id_;
    Button members_;
    Button leave_;
    TextBox composer_;
    Button post_;
    ScrollView scroll_;
    PostList list_;
    std::vector<Rectangle> remove_rects_;
    std::vector<int> remove_ids_;
    float header_bottom_;
    bool can_view_;
};
