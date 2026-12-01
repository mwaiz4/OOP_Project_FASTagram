#include "ui/views/PostGrid.h"

#include "core/Theme.h"
#include "models/Post.h"
#include "ui/Input.h"
#include "ui/screens/ScreenManager.h"
#include "ui/views/PostCard.h"
#include "ui/views/PostCardFactory.h"
#include "ui/widgets/ScrollView.h"

PostGrid::PostGrid(AppContext& ctx, ScreenManager& screens)
    : ctx_(ctx), screens_(screens), hovered_(-1) {}

PostGrid::~PostGrid() {
    for (PostCard* card : cards_) {
        delete card;
    }
}

void PostGrid::set_posts(const std::vector<Post*>& posts) {
    std::vector<int> ids;
    for (const Post* post : posts) {
        ids.push_back(post->id());
    }
    if (posts == posts_ && ids == ids_) {
        return;
    }
    for (PostCard* card : cards_) {
        delete card;
    }
    cards_.clear();
    posts_ = posts;
    ids_ = ids;
    for (Post* post : posts_) {
        cards_.push_back(PostCardFactory::create(ctx_, screens_, *post));
    }
}

bool PostGrid::empty() const { return cards_.empty(); }

float PostGrid::update(float x, float y, float width, const ScrollView& view) {
    const float gap = 3.0f;
    const float side = (width - 2.0f * gap) / 3.0f;
    tiles_.clear();
    hovered_ = -1;
    for (std::size_t i = 0; i < cards_.size(); ++i) {
        const float col = static_cast<float>(i % 3);
        const float row = static_cast<float>(i / 3);
        const Rectangle tile{x + col * (side + gap), y + row * (side + gap), side, side};
        tiles_.push_back(tile);
        if (!view.is_visible(tile.y, tile.height)) {
            continue;
        }
        if (Input::hover(tile)) {
            hovered_ = static_cast<int>(i);
            Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        if (Input::clicked(tile)) {
            screens_.open_post(cards_[i]->post_id());
        }
    }
    const std::size_t rows = (cards_.size() + 2) / 3;
    return rows == 0 ? 0.0f : static_cast<float>(rows) * (side + gap) - gap;
}

void PostGrid::draw(const ScrollView& view) const {
    for (std::size_t i = 0; i < cards_.size() && i < tiles_.size(); ++i) {
        const Rectangle& tile = tiles_[i];
        if (!view.is_visible(tile.y, tile.height)) {
            continue;
        }
        cards_[i]->draw_tile(tile);
        if (static_cast<int>(i) == hovered_) {
            DrawRectangleRec(tile, Fade(BLACK, 0.12f));
        }
    }
}
