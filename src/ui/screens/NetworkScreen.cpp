#include "ui/screens/NetworkScreen.h"

#include "core/TextParser.h"
#include "core/Theme.h"
#include "core/ValidationError.h"
#include "services/AppContext.h"
#include "services/NetworkLink.h"
#include "ui/Typography.h"
#include "ui/screens/ScreenManager.h"

#include <algorithm>
#include <string>

namespace {

// "192.168.1.20" or "192.168.1.20:50600"
bool split_address(const std::string& typed, std::string& host, std::uint16_t& port) {
    const std::size_t colon = typed.rfind(':');
    host = typed.substr(0, colon);
    port = NetworkLink::kDefaultPort;
    if (colon != std::string::npos) {
        try {
            const int number = std::stoi(typed.substr(colon + 1));
            if (number < 1 || number > 65535) {
                return false;
            }
            port = static_cast<std::uint16_t>(number);
        } catch (const std::logic_error&) {
            return false;
        }
    }
    return !host.empty();
}

const char* state_name(NetworkLink::State state) {
    switch (state) {
    case NetworkLink::State::Off: return "Off";
    case NetworkLink::State::Listening: return "Waiting";
    case NetworkLink::State::Connecting: return "Connecting";
    case NetworkLink::State::Connected: return "Connected";
    }
    return "";
}

} // namespace

NetworkScreen::NetworkScreen(AppContext& ctx, ScreenManager& screens)
    : Screen(ctx, screens), address_("Their address, e.g. 192.168.1.20", 60), wait_("Wait for a connection"),
      connect_("Connect"), open_chat_("Open the chat"), disconnect_("Disconnect", Button::Style::Outline),
      section_y_{0.0f, 0.0f, 0.0f} {}

std::string NetworkScreen::title() const { return "Connect computers"; }

void NetworkScreen::on_show() { my_addresses_ = NetworkLink::local_addresses(); }

void NetworkScreen::update(float seconds) {
    NetworkLink& link = ctx_.network;
    const Rectangle c = content();
    const float x = c.x + 16.0f;
    const float width = c.width - 32.0f;
    float y = c.y + 8.0f;

    section_y_[0] = y;  // THIS COMPUTER
    y += 30.0f + 22.0f * static_cast<float>(std::max<std::size_t>(1, my_addresses_.size())) + 30.0f;
    const bool waiting = link.state() == NetworkLink::State::Listening;
    wait_.set_label(waiting ? "Stop waiting" : "Wait for a connection");
    wait_.set_bounds(Rectangle{x, y, width, 42.0f});
    y += 58.0f;

    section_y_[1] = y;  // CONNECT
    y += 30.0f;
    address_.set_bounds(Rectangle{x, y, width - 112.0f, 42.0f});
    connect_.set_bounds(Rectangle{x + width - 104.0f, y, 104.0f, 42.0f});
    y += 58.0f;

    section_y_[2] = y;  // STATUS
    y += 60.0f;
    const bool connected = link.state() == NetworkLink::State::Connected && link.remote_id() != 0;
    open_chat_.set_visible(connected);
    disconnect_.set_visible(link.state() != NetworkLink::State::Off);
    open_chat_.set_bounds(Rectangle{x, y, width, 42.0f});
    disconnect_.set_bounds(Rectangle{x, y + (connected ? 52.0f : 0.0f), width, 42.0f});

    address_.update(seconds);
    wait_.update(seconds);
    connect_.update(seconds);
    open_chat_.update(seconds);
    disconnect_.update(seconds);

    if (wait_.clicked()) {
        if (waiting) {
            link.disconnect();
        } else {
            screens_.attempt([&]() { link.listen(NetworkLink::kDefaultPort, ctx_.my_id()); });
        }
    }
    if (connect_.clicked() || address_.submitted()) {
        std::string host;
        std::uint16_t port = 0;
        if (!split_address(TextParser::trim(address_.text()), host, port)) {
            screens_.toast("Type an address such as 192.168.1.20");
        } else {
            screens_.attempt([&]() { link.connect(host, port, ctx_.my_id()); });
        }
    }
    if (open_chat_.clicked()) {
        screens_.open_chat_with(link.remote_id());
    }
    if (disconnect_.clicked()) {
        link.disconnect();
        screens_.toast("Disconnected");
    }
}

void NetworkScreen::draw() const {
    const Theme& theme = Theme::get();
    const Rectangle c = content();
    const NetworkLink& link = ctx_.network;
    const float x = c.x + 16.0f;

    Typography::draw("THIS COMPUTER", x, section_y_[0] + 10.0f, 12.0f, theme.text_muted, true);
    float y = section_y_[0] + 32.0f;
    if (my_addresses_.empty()) {
        Typography::draw("No network address found", x, y, 15.0f, theme.text);
        y += 22.0f;
    }
    for (const std::string& address : my_addresses_) {
        Typography::draw(address, x, y, 16.0f, theme.text, true);
        y += 22.0f;
    }
    Typography::draw("Port " + std::to_string(NetworkLink::kDefaultPort) +
                         ". Tell the other person one of these addresses.",
                     x, y + 4.0f, 12.0f, theme.text_muted);
    wait_.draw();

    Typography::draw("CONNECT TO ANOTHER COMPUTER", x, section_y_[1] + 10.0f, 12.0f, theme.text_muted, true);
    address_.draw();
    connect_.draw();

    Typography::draw("STATUS", x, section_y_[2] + 10.0f, 12.0f, theme.text_muted, true);
    const Color dot = link.state() == NetworkLink::State::Connected ? theme.success
                      : link.state() == NetworkLink::State::Off ? theme.text_muted
                                                                : theme.warning;
    DrawCircleV(Vector2{x + 6.0f, section_y_[2] + 41.0f}, 5.0f, dot);
    Typography::draw(state_name(link.state()), x + 18.0f, section_y_[2] + 32.0f, 15.0f, theme.text, true);
    Typography::draw(Typography::ellipsize(link.status(), 12.0f, c.width - 32.0f), x, section_y_[2] + 52.0f, 12.0f,
                     theme.text_muted);
    open_chat_.draw();
    disconnect_.draw();
}
