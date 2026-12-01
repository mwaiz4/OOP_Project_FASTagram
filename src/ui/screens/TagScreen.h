#pragma once

#include "ui/screens/Screen.h"
#include "ui/views/PostList.h"
#include "ui/widgets/ScrollView.h"

// The page of one #tag (Q2): every visible post with that tag, answered by
// the tag index of tags.txt.
class TagScreen : public Screen {
public:
    TagScreen(AppContext& ctx, ScreenManager& screens, const std::string& tag);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    std::string tag_;
    ScrollView scroll_;
    PostList list_;
};
