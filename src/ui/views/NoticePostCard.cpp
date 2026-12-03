#include "ui/views/NoticePostCard.h"

#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/NoticePost.h"
#include "ui/Paint.h"
#include "ui/Typography.h"

NoticePostCard::NoticePostCard(AppContext& ctx, ScreenManager& screens, NoticePost& post)
    : PostCard(ctx, screens, post), notice_(post) {}

bool NoticePostCard::shows_caption() const { return false; }

float NoticePostCard::body_height(float width) const {
    const float inner = width - 64.0f;
    return 52.0f + Typography::wrapped_height(notice_.title(), inner, 19.0f, true) +
           Typography::wrapped_height(TextParser::plain(notice_.caption()), inner, 15.0f) + 28.0f;
}

void NoticePostCard::draw_body(Rectangle body) const {
    const Theme& theme = Theme::get();
    const Rectangle panel{body.x + 16.0f, body.y + 4.0f, body.width - 32.0f, body.height - 8.0f};
    Paint::panel(panel, Paint::blend(theme.surface, theme.warning, 0.14f), 14.0f);
    Paint::outline(panel, Paint::blend(theme.border, theme.warning, 0.5f), 14.0f, 1.5f);
    Icons::draw(Icon::Megaphone, Vector2{panel.x + 26.0f, panel.y + 26.0f}, 22.0f, theme.warning);
    Typography::draw("NOTICE  ·  PINNED", panel.x + 46.0f, panel.y + 18.0f, 12.0f, theme.warning, true);
    float y = panel.y + 46.0f;
    y += Typography::draw_wrapped(notice_.title(), panel.x + 16.0f, y, panel.width - 32.0f, 19.0f, theme.text, true);
    Typography::draw_wrapped(TextParser::plain(notice_.caption()), panel.x + 16.0f, y + 4.0f, panel.width - 32.0f, 15.0f,
                             theme.text_muted);
}

void NoticePostCard::draw_tile(Rectangle tile) const {
    const Theme& theme = Theme::get();
    DrawRectangleRec(tile, Paint::blend(theme.surface, theme.warning, 0.2f));
    Icons::draw(Icon::Megaphone, Vector2{tile.x + tile.width - 20.0f, tile.y + tile.height - 20.0f}, 18.0f,
                theme.warning);
    draw_tile_label(tile, notice_.title());
}
