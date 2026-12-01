#include "models/BotAccount.h"

#include "core/TextParser.h"

BotAccount::BotAccount() = default;

BotAccount::BotAccount(const std::string& username, const std::string& display_name,
                       const std::string& password)
    : Account(username, display_name, password) {}

std::string BotAccount::reply_to(const std::string& message) const {
    const std::string text = TextParser::lower(message);
    const auto has = [&text](const char* word) { return text.find(word) != std::string::npos; };

    if (has("hello") || has("hi") || has("salam") || has("hey")) {
        return "Hey! I'm FASTbot, your practice partner. Send me anything and I'll reply.";
    }
    if (has("exam") || has("quiz") || has("midterm")) {
        return "Good luck with the exam! Short breaks every hour help a lot.";
    }
    if (has("?")) {
        return "Good question. Try asking in a study group too, someone there will know.";
    }
    if (has("thank")) {
        return "Any time!";
    }
    if (has("bye")) {
        return "See you around campus!";
    }

    static const char* const replies[] = {
        "Nice! Tell me more.",
        "Got it. I've marked your message as seen.",
        "That sounds great. Have you posted about it yet?",
        "Interesting! I'm only a bot, but I'm listening.",
    };
    std::size_t sum = 0;
    for (unsigned char c : text) {
        sum += c;
    }
    return replies[sum % 4];
}

AccountType BotAccount::type() const { return AccountType::Bot; }
std::string BotAccount::badge() const { return "Bot"; }
std::string BotAccount::subtitle() const { return "Practice partner"; }
bool BotAccount::is_bot() const { return true; }
