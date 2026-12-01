#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/LinkText.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

#include <map>
#include <memory>
#include <vector>

class Comment;
class Post;
class PostCard;

// 05 · One post with its comments (I2, I3, P5). Replies nest under their
// comment at any depth through the same code, can be collapsed, liked and
// deleted by whoever the account says may delete them.
class PostDetailScreen : public Screen {
public:
    PostDetailScreen(AppContext& ctx, ScreenManager& screens, int post_id);
    ~PostDetailScreen() override;

    std::string title() const override;
    void update(float seconds) override;
    void draw() const override;

private:
    struct Row {
        Comment* comment;
        int depth;
        Rectangle area;
        Rectangle name;
        Rectangle like;
        Rectangle reply;
        Rectangle remove;
        Rectangle toggle;
        bool can_delete;
    };

    void add_rows(const std::vector<Comment*>& comments, int depth, float& y, float width, float seconds);
    void send();

    int post_id_;
    Post* post_;
    std::unique_ptr<PostCard> card_;
    ScrollView scroll_;
    TextBox input_;
    IconButton send_;
    IconButton cancel_reply_;
    int replying_to_;
    std::map<int, LinkText> texts_;  // one laid-out text per comment Id
    std::vector<Row> rows_;
    float comments_label_y_;
};
