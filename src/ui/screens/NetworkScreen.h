#pragma once

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/TextBox.h"

#include "core/Array.h"

#include <string>

// Messages between two computers (B2). One person waits for a connection,
// the other types their address and connects; then both chat as usual. The
// screen only starts and stops the NetworkLink and shows its state.
class NetworkScreen : public Screen {
public:
    NetworkScreen(AppContext& ctx, ScreenManager& screens);

    std::string title() const override;
    void on_show() override;
    void update(float seconds) override;
    void draw() const override;

private:
    TextBox address_;
    Button wait_;
    Button connect_;
    Button open_chat_;
    Button disconnect_;
    Array<std::string> my_addresses_;
    float section_y_[3];
};
