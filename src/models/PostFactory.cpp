#include "models/PostFactory.h"

#include "core/PermissionError.h"
#include "core/ValidationError.h"
#include "models/Account.h"
#include "models/CarouselPost.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/TextPost.h"
#include "models/VideoPost.h"

#include <stdexcept>
#include <string>

Post* PostFactory::create(std::uint8_t type_tag) {
    switch (static_cast<PostType>(type_tag)) {
    case PostType::Photo: return new PhotoPost();
    case PostType::Text: return new TextPost();
    case PostType::Carousel: return new CarouselPost();
    case PostType::Poll: return new PollPost();
    case PostType::Notice: return new NoticePost();
    case PostType::LostFound: return new LostFoundPost();
    case PostType::Video: return new VideoPost();
    }
    throw std::runtime_error("Unknown post type tag " + std::to_string(type_tag));
}

Post* PostFactory::create(const PostDraft& draft, const Account& author, const Time& now) {
    const int author_id = author.id();
    switch (draft.type) {
    case PostType::Photo:
        if (draft.images.empty()) {
            throw ValidationError("Pick a picture first");
        }
        return new PhotoPost(author_id, now, draft.caption, draft.images.front(), draft.group_id);
    case PostType::Text:
        return new TextPost(author_id, now, draft.caption, draft.group_id);
    case PostType::Carousel:
        return new CarouselPost(author_id, now, draft.caption, draft.images, draft.group_id);
    case PostType::Poll:
        return new PollPost(author_id, now, draft.caption, draft.options, draft.group_id);
    case PostType::Notice:
        // The permission is asked from the account, polymorphically.
        if (!author.can_post_notice()) {
            throw PermissionError("Only faculty, societies and admins can post notices");
        }
        if (draft.group_id != 0) {
            throw ValidationError("Notices cannot be posted inside a group");
        }
        return new NoticePost(author_id, now, draft.title, draft.caption);
    case PostType::LostFound:
        if (draft.group_id != 0) {
            throw ValidationError("Lost and found items go on the campus board");
        }
        return new LostFoundPost(author_id, now, draft.item, draft.place, draft.found,
                                 draft.caption);
    case PostType::Video:
        if (draft.video.empty() || draft.images.empty()) {
            throw ValidationError("Pick a video first");
        }
        return new VideoPost(author_id, now, draft.caption, draft.video, draft.images.front(), draft.milliseconds,
                             draft.group_id);
    }
    throw ValidationError("Unknown kind of post");
}
