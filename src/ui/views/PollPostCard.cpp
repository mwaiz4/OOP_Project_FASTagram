#include "ui/views/PollPostCard.h"

#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/PollPost.h"
#include "services/AppContext.h"
#include "services/PostManager.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

PollPostCard::PollPostCard(AppContext& ctx, ScreenManager& screens, PollPost& post)
    : PostCard(ctx, screens, post), poll_(post), hovered_(-1) {}

bool PollPostCard::shows_caption() const { return false; }

float PollPostCard::question_height(float width) const {
    return Typography::wrapped_height(TextParser::plain(poll_.caption()), width - 32.0f, 18.0f, true);
}

float PollPostCard::body_height(float width) const {
    return question_height(width) + 16.0f + static_cast<float>(poll_.option_count()) * 50.0f + 26.0f;
}

Rectangle PollPostCard::option_rect(Rectangle body, std::size_t index) const {
    const float top = body.y + question_height(body.width) + 14.0f;
    return Rectangle{body.x + 16.0f, top + static_cast<float>(index) * 50.0f, body.width - 32.0f, 42.0f};
}

void PollPostCard::update_body(Rectangle body, float) {
    hovered_ = -1;
    if (poll_.has_voted(ctx_.my_id())) {
        return;
    }
    for (std::size_t i = 0; i < poll_.option_count(); ++i) {
        const Rectangle r = option_rect(body, i);
        if (Input::hover(r)) {
            hovered_ = static_cast<int>(i);
            Input::request_cursor(MOUSE_CURSOR_POINTING_HAND);
        }
        if (Input::clicked(r)) {
            const int option = static_cast<int>(i);
            screens_.attempt([this, option]() { ctx_.posts.vote(poll_.id(), ctx_.my_id(), option); });
        }
    }
}

void PollPostCard::draw_body(Rectangle body) const {
    const Theme& theme = Theme::get();
    Typography::draw_wrapped(TextParser::plain(poll_.caption()), body.x + 16.0f, body.y + 4.0f, body.width - 32.0f, 18.0f,
                             theme.text, true);
    const int mine = poll_.voted_option(ctx_.my_id());
    const bool show_results = mine >= 0;
    const int total = poll_.total_votes();
    for (std::size_t i = 0; i < poll_.option_count(); ++i) {
        const Rectangle r = option_rect(body, i);
        const bool chosen = static_cast<int>(i) == mine;
        Paint::panel(r, static_cast<int>(i) == hovered_ ? theme.surface_alt : theme.surface, 12.0f);
        if (show_results && total > 0) {
            const float share = static_cast<float>(poll_.votes_for(i)) / static_cast<float>(total);
            Paint::panel(Rectangle{r.x, r.y, r.width * share, r.height},
                         chosen ? Fade(theme.accent, 0.35f) : theme.surface_alt, 12.0f);
        }
        Paint::outline(r, chosen ? theme.accent : theme.border, 12.0f, chosen ? 2.0f : 1.2f);
        Typography::draw(poll_.option(i), r.x + 14.0f, r.y + 12.0f, 15.0f, theme.text, chosen);
        if (show_results) {
            const int percent = total == 0 ? 0 : poll_.votes_for(i) * 100 / total;
            const std::string label = std::to_string(percent) + "%";
            Typography::draw(label, r.x + r.width - 14.0f - Typography::measure(label, 15.0f, true), r.y + 12.0f,
                             15.0f, theme.text, true);
        }
    }
    const std::string footer = std::to_string(total) + (total == 1 ? " vote" : " votes") +
                               (show_results ? "" : "  ·  tap an option to vote");
    Typography::draw(footer, body.x + 16.0f, body.y + body.height - 22.0f, 13.0f, theme.text_muted);
}

void PollPostCard::draw_tile(Rectangle tile) const {
    const Theme& theme = Theme::get();
    DrawRectangleRec(tile, theme.surface_alt);
    Paint::pill("POLL", tile.x + 8.0f, tile.y + tile.height - 28.0f, 11.0f, theme.accent, theme.accent_text);
    draw_tile_label(tile, poll_.caption());
}
