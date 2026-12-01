#include "ui/views/PostList.h"

#include "models/Post.h"

#include "ui/views/PostCard.h"
#include "ui/views/PostCardFactory.h"
#include "ui/widgets/ScrollView.h"

PostList::PostList(AppContext& ctx, ScreenManager& screens)
    : ctx_(ctx), screens_(screens) {}

PostList::~PostList() {
    clear();
}

void PostList::clear() {
    for (PostCard* card : cards_) {
        delete card;
    }
    cards_.clear();
    posts_.clear();
    ids_.clear();
    rects_.clear();
}

void PostList::set_posts(const std::vector<Post*>& posts) {
    std::vector<int> ids;
    for (const Post* post : posts) {
        ids.push_back(post->id());
    }
    if (posts == posts_ && ids == ids_) {
        return;  // same posts in the same order: keep the cards
    }
    clear();
    posts_ = posts;
    ids_ = ids;
    for (Post* post : posts_) {
        cards_.push_back(PostCardFactory::create(ctx_, screens_, *post));
    }
}

bool PostList::empty() const { return cards_.empty(); }
std::size_t PostList::size() const { return cards_.size(); }
const PostCard& PostList::card(std::size_t index) const { return *cards_.at(index); }
Rectangle PostList::rect(std::size_t index) const { return rects_.at(index); }

float PostList::update(float x, float y, float width, const ScrollView& view, float seconds) {
    rects_.clear();
    float cursor = y;
    for (PostCard* card : cards_) {
        const Rectangle area{x, cursor, width, card->height(width)};
        rects_.push_back(area);
        if (view.is_visible(area.y, area.height)) {
            card->update(area, seconds);
        }
        cursor += area.height;
    }
    return cursor - y;
}

void PostList::draw(const ScrollView& view) const {
    // One loop draws every kind of post through the base class (F1).
    for (std::size_t i = 0; i < cards_.size() && i < rects_.size(); ++i) {
        if (view.is_visible(rects_[i].y, rects_[i].height)) {
            cards_[i]->draw(rects_[i]);
        }
    }
}
