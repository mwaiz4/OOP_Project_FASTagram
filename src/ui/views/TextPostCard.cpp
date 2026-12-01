#include "ui/views/TextPostCard.h"

#include "core/Theme.h"
#include "models/TextPost.h"
#include "services/AppContext.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>

TextPostCard::TextPostCard(AppContext& ctx, ScreenManager& screens, TextPost& post)
    : PostCard(ctx, screens, post) {}

bool TextPostCard::shows_caption() const { return false; }

float TextPostCard::body_height(float width) const {
    text_.set(post_.caption(), 21.0f, width - 72.0f);
    return std::max(150.0f, text_.height() + 64.0f);
}

void TextPostCard::update_body(Rectangle body, float seconds) {
    text_.set_position(body.x + 36.0f, body.y + (body.height - text_.height()) / 2.0f);
    text_.update(seconds);
    if (text_.link_clicked()) {
        const TextParser::Token& token = text_.clicked_link();
        if (token.kind == TextParser::Token::Kind::Hashtag) {
            screens_.open_tag(token.value);
        } else {
            screens_.open_profile_by_username(token.value);
        }
    }
}

void TextPostCard::draw_body(Rectangle body) const {
    const Theme& theme = Theme::get();
    const Color tint = Paint::tint_for(post_.author_id());
    Paint::panel(Rectangle{body.x + 16.0f, body.y + 8.0f, body.width - 32.0f, body.height - 16.0f},
                 Paint::blend(theme.surface, tint, 0.22f), 16.0f);
    text_.set_position(body.x + 36.0f, body.y + (body.height - text_.height()) / 2.0f);
    text_.draw();
}

void TextPostCard::draw_tile(Rectangle tile) const {
    const Theme& theme = Theme::get();
    DrawRectangleRec(tile, Paint::blend(theme.surface, Paint::tint_for(post_.author_id()), 0.3f));
    draw_tile_label(tile, post_.caption());
}
