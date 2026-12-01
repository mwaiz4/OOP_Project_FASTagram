#pragma once

#include "ui/screens/Screen.h"
#include "ui/views/PostList.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

#include <vector>

// 12 · Society page (X5). A society account with its members (held by Id in
// its group), committee and posts, and a Join / Leave button.
class SocietyScreen : public Screen {
public:
    SocietyScreen(AppContext& ctx, ScreenManager& screens, int account_id);

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    int account_id_;
    Button join_;
    Button members_;
    ScrollView scroll_;
    PostList list_;
    std::vector<int> committee_;
    std::vector<Rectangle> committee_rects_;
    float header_bottom_;
};
