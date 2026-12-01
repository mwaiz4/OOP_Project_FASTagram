#include "ui/views/LostFoundPostCard.h"

#include "core/Theme.h"
#include "models/LostFoundPost.h"
#include "services/AppContext.h"
#include "services/PostManager.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

LostFoundPostCard::LostFoundPostCard(AppContext& ctx, ScreenManager& screens, LostFoundPost& post)
    : PostCard(ctx, screens, post), item_(post), claim_("Mark claimed", Button::Style::Outline) {
    claim_.set_font_size(14.0f);
}

bool LostFoundPostCard::can_claim() const {
    return item_.is_open() && item_.author_id() == ctx_.my_id();
}

float LostFoundPostCard::body_height(float) const {
    return can_claim() ? 136.0f : 96.0f;
}

void LostFoundPostCard::update_body(Rectangle body, float seconds) {
    claim_.set_visible(can_claim());
    claim_.set_bounds(Rectangle{body.x + 16.0f, body.y + body.height - 46.0f, 150.0f, 38.0f});
    claim_.update(seconds);
    if (claim_.clicked()) {
        if (screens_.attempt([this]() { ctx_.posts.claim(item_.id(), ctx_.my_id()); })) {
            screens_.toast("Marked as claimed");
        }
    }
}

void LostFoundPostCard::draw_body(Rectangle body) const {
    const Theme& theme = Theme::get();
    const Rectangle panel{body.x + 16.0f, body.y + 4.0f, body.width - 32.0f, 84.0f};
    Paint::panel(panel, theme.surface_alt, 14.0f);
    float x = panel.x + 14.0f;
    x += Paint::pill(item_.is_found_item() ? "FOUND" : "LOST", x, panel.y + 12.0f, 11.0f,
                     item_.is_found_item() ? theme.success : theme.danger, WHITE) + 8.0f;
    Paint::pill(item_.is_open() ? "OPEN" : "CLAIMED", x, panel.y + 12.0f, 11.0f,
                item_.is_open() ? theme.surface : theme.text_muted, item_.is_open() ? theme.text : theme.surface);
    Typography::draw(Typography::ellipsize(item_.item(), 18.0f, panel.width - 28.0f, true), panel.x + 14.0f,
                     panel.y + 38.0f, 18.0f, theme.text, true);
    Typography::draw("at " + Typography::ellipsize(item_.place(), 14.0f, panel.width - 50.0f), panel.x + 14.0f,
                     panel.y + 61.0f, 14.0f, theme.text_muted);
    claim_.draw();
}

void LostFoundPostCard::draw_tile(Rectangle tile) const {
    const Theme& theme = Theme::get();
    DrawRectangleRec(tile, theme.surface_alt);
    Paint::pill(item_.is_found_item() ? "FOUND" : "LOST", tile.x + 8.0f, tile.y + tile.height - 28.0f, 11.0f,
                item_.is_found_item() ? theme.success : theme.danger, WHITE);
    draw_tile_label(tile, item_.item());
}
