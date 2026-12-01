#include "ui/views/PostCardFactory.h"

#include "models/CarouselPost.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/TextPost.h"
#include "ui/views/CarouselPostCard.h"
#include "ui/views/LostFoundPostCard.h"
#include "ui/views/NoticePostCard.h"
#include "ui/views/PhotoPostCard.h"
#include "ui/views/PollPostCard.h"
#include "ui/views/TextPostCard.h"

#include <stdexcept>

PostCard* PostCardFactory::create(AppContext& ctx, ScreenManager& screens, Post& post) {
    switch (post.type()) {
    case PostType::Photo: return new PhotoPostCard(ctx, screens, static_cast<PhotoPost&>(post));
    case PostType::Text: return new TextPostCard(ctx, screens, static_cast<TextPost&>(post));
    case PostType::Carousel: return new CarouselPostCard(ctx, screens, static_cast<CarouselPost&>(post));
    case PostType::Poll: return new PollPostCard(ctx, screens, static_cast<PollPost&>(post));
    case PostType::Notice: return new NoticePostCard(ctx, screens, static_cast<NoticePost&>(post));
    case PostType::LostFound: return new LostFoundPostCard(ctx, screens, static_cast<LostFoundPost&>(post));
    }
    throw std::logic_error("No card for this kind of post");
}
