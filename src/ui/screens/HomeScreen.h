#pragma once

#include "services/FollowingOnlyOrder.h"
#include "services/MostLikedOrder.h"
#include "services/NewestFirstOrder.h"
#include "ui/screens/Screen.h"
#include "ui/views/PostList.h"
#include "ui/widgets/Chip.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/ScrollView.h"

#include <vector>

class Post;

// 02 · Home feed (F1, F4, X2). Posts from followed accounts, every kind
// mixed, in whichever order functor the user picked; the latest notice is
// pinned above them and opens the campus board.
class HomeScreen : public Screen {
public:
    HomeScreen(AppContext& ctx, ScreenManager& screens);

    void on_show() override;
    void update(float seconds) override;
    void draw() const override;
    void update_top_bar(Rectangle bar, float seconds) override;
    void draw_top_bar(Rectangle bar) const override;

private:
    void refresh(bool force);

    NewestFirstOrder newest_;
    MostLikedOrder most_liked_;
    FollowingOnlyOrder following_;
    std::vector<const FeedOrder*> orders_;
    std::size_t order_index_;

    ScrollView scroll_;
    PostList list_;
    std::vector<Chip> order_chips_;
    IconButton chats_;
    IconButton groups_;
    Post* notice_;
    Rectangle notice_rect_;
    float list_top_;
    int seen_posts_;
    int seen_users_;
    std::size_t seen_order_;
};
