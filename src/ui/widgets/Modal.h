#pragma once

#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/Widget.h"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// The one dialog class of the program (T4): "Are you sure?" confirmations,
// a single text prompt, a plain message, or a short menu of choices. While it
// is open everything behind it is blocked.
class Modal : public Widget {
public:
    Modal();

    void confirm(const std::string& title, const std::string& message, const std::string& yes_label,
                 bool danger, std::function<void()> on_yes);
    void prompt(const std::string& title, const std::string& initial, std::size_t max_length,
                std::function<void(const std::string&)> on_submit);
    void alert(const std::string& title, const std::string& message);
    void choices(const std::string& title,
                 const std::vector<std::pair<std::string, std::function<void()>>>& options);

    bool is_open() const;
    void close();

    void update(float seconds) override;
    void draw() const override;

private:
    enum class Kind { Confirm, Prompt, Alert, Choices };

    void open(Kind kind, const std::string& title, const std::string& message);
    void layout();

    bool open_;
    Kind kind_;
    std::string title_;
    std::string message_;
    Button primary_;
    Button secondary_;
    TextBox input_;
    std::vector<std::unique_ptr<Button>> options_;  // owned option buttons
    std::vector<std::function<void()>> option_actions_;
    std::function<void()> on_yes_;
    std::function<void(const std::string&)> on_submit_;
};
