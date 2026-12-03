#pragma once

#include "ui/screens/Screen.h"
#include "ui/views/PostGrid.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/ScrollView.h"

// 06 · Profile (R1, R2, R4, A5, X8, D5, P8). Shows an account together with
// its posts: counts, badges and a photo grid. As the Profile tab it always
// shows the signed-in account; on your own profile a Saved tab beside Posts
// shows your saved collection (P8).
class ProfileScreen : public Screen {
public:
    // account_id is ignored when is_tab is true.
    ProfileScreen(AppContext& ctx, ScreenManager& screens, int account_id, bool is_tab);

    std::string title() const override;
    void on_show() override;
    void update(float seconds) override;
    void draw() const override;
    void update_top_bar(Rectangle bar, float seconds) override;
    void draw_top_bar(Rectangle bar) const override;

private:
    int account_id() const;
    void open_menu();
    void primary_action();
    void secondary_action();

    int account_id_;
    bool is_tab_;
    ScrollView scroll_;
    PostGrid grid_;
    Avatar avatar_;
    Button primary_;
    Button secondary_;
    Button society_;
    IconButton gear_;
    IconButton menu_;
    Rectangle followers_rect_;
    Rectangle following_rect_;
    float header_height_;
    float grid_top_;
    bool can_see_;
    bool show_saved_;         // the Saved tab is selected (own profile only)
    Rectangle posts_tab_;
    Rectangle saved_tab_;
};
