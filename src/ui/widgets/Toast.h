#pragma once

#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

#include <functional>
#include <string>

// A short message at the bottom of the column ("Saved", "Post deleted ·
// Undo") that disappears by itself (T4). The same toast serves the whole
// program.
class Toast : public Widget {
public:
    Toast();

    void show(const std::string& message, float seconds = 2.5f);
    void show_with_action(const std::string& message, const std::string& action_label,
                          std::function<void()> action, float seconds);
    bool is_showing() const;
    void hide();

    void update(float seconds) override;
    void draw() const override;

private:
    std::string message_;
    float remaining_;
    Button action_;
    std::function<void()> on_action_;
};
