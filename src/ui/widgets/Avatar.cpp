#include "ui/widgets/Avatar.h"

#include "core/Theme.h"
#include "models/Account.h"
#include "services/ImageStore.h"
#include "ui/Input.h"
#include "ui/Paint.h"
#include "ui/Typography.h"

#include <algorithm>
#include <cctype>
#include <vector>

Avatar::Avatar(ImageStore& images)
    : images_(images), account_(nullptr), clicked_(false) {}

void Avatar::set_account(const Account* account) { account_ = account; }
bool Avatar::clicked() const { return clicked_; }

void Avatar::update(float seconds) {
    Widget::update(seconds);
    clicked_ = visible_ && enabled_ && hovered_ && Input::clicked(bounds_);
}

bool Avatar::hit_test(Vector2 point) const {
    const Vector2 center{bounds_.x + bounds_.width / 2.0f, bounds_.y + bounds_.height / 2.0f};
    return CheckCollisionPointCircle(point, center, std::min(bounds_.width, bounds_.height) / 2.0f);
}

void Avatar::draw() const {
    if (visible_) {
        paint(images_, account_,
              Vector2{bounds_.x + bounds_.width / 2.0f, bounds_.y + bounds_.height / 2.0f},
              std::min(bounds_.width, bounds_.height) / 2.0f, hovered_);
    }
}

void Avatar::paint(ImageStore& images, const Account* account, Vector2 center, float radius, bool ring) {
    const Theme& theme = Theme::get();
    if (account == nullptr) {
        DrawCircleV(center, radius, theme.surface_alt);
        return;
    }
    const Texture2D* texture = account->avatar().empty() ? nullptr : images.texture(account->avatar());
    if (texture != nullptr) {
        // Avatar pictures are saved already cut to a circle.
        DrawTexturePro(*texture,
                       Rectangle{0.0f, 0.0f, static_cast<float>(texture->width), static_cast<float>(texture->height)},
                       Rectangle{center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f},
                       Vector2{0.0f, 0.0f}, 0.0f, WHITE);
    } else {
        DrawCircleV(center, radius, Paint::tint_for(account->id()));
        // First letter of the first and the last word: "Dr. Imran Khan" -> "DK".
        std::string initials;
        const std::string& name = account->display_name();
        std::vector<char> starts;
        for (std::size_t i = 0; i < name.size(); ++i) {
            if ((i == 0 || name[i - 1] == ' ') && std::isalpha(static_cast<unsigned char>(name[i]))) {
                starts.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(name[i]))));
            }
        }
        if (!starts.empty()) {
            initials += starts.front();
            if (starts.size() > 1) {
                initials += starts.back();
            }
        }
        Typography::draw_centered(initials, Rectangle{center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f},
                                  radius * 0.8f, WHITE, true);
    }
    if (ring) {
        DrawRing(center, radius, radius + 2.0f, 0.0f, 360.0f, 36, theme.accent);
    }
}
