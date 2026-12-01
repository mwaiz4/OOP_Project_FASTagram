// Tests for src/core: Time (P7), RollNumber (X1), Session (A2, A7),
// TextParser (P6), Config (D2), Picture (C3), BinaryIO (D1), EventBus (N3).

#include "TestFramework.h"

#include "core/BinaryIO.h"
#include "core/Config.h"
#include "core/EventBus.h"
#include "core/EventListener.h"
#include "core/FileError.h"
#include "core/Picture.h"
#include "core/RollNumber.h"
#include "core/Session.h"
#include "core/TextParser.h"
#include "core/Time.h"
#include "core/ValidationError.h"

#include <ctime>
#include <sstream>

namespace {
Time::seconds_type fake_now = 0;
Time::seconds_type fake_clock() { return fake_now; }

// A local-time noon, so "Yesterday" does not depend on the time zone.
Time::seconds_type local_noon(int year, int month, int day) {
    std::tm parts{};
    parts.tm_year = year - 1900;
    parts.tm_mon = month - 1;
    parts.tm_mday = day;
    parts.tm_hour = 12;
    parts.tm_isdst = -1;
    return static_cast<Time::seconds_type>(std::mktime(&parts));
}
} // namespace

TEST("P7 time labels: just now, minutes, hours, yesterday, date") {
    fake_now = local_noon(2026, 3, 14);
    Time::set_clock(fake_clock);
    const Time now = Time::now();
    CHECK_EQ(Time(fake_now - 20).label(), std::string("Just now"));
    CHECK_EQ(Time(fake_now - 120).label(), std::string("2 min ago"));
    CHECK_EQ(Time(fake_now - 3 * 3600).label(), std::string("3 h ago"));
    CHECK_EQ(Time(local_noon(2026, 3, 13)).label(), std::string("Yesterday"));
    CHECK_EQ(Time(local_noon(2026, 3, 12)).label(), std::string("12 Mar"));
    CHECK_EQ(Time(local_noon(2026, 3, 1)).label(), std::string("1 Mar"));
    CHECK(now.day_number() - Time(local_noon(2026, 3, 13)).day_number() == 1);
    Time::set_clock(nullptr);
}

TEST("P7 Time operators compare and subtract") {
    const Time a(1000);
    const Time b(1500);
    CHECK(a < b);
    CHECK(b > a);
    CHECK(a <= a);
    CHECK(b >= a);
    CHECK(a != b);
    CHECK_EQ(b - a, 500LL);
    CHECK((a + 500) == b);
    CHECK_THROWS(Time(-1), std::invalid_argument);
}

TEST("X1 roll numbers validate themselves") {
    CHECK(RollNumber::is_valid("i26-1234"));
    CHECK(RollNumber::is_valid("L24-0001"));
    CHECK(!RollNumber::is_valid("x26-1234"));   // unknown campus
    CHECK(!RollNumber::is_valid("i26_1234"));
    CHECK(!RollNumber::is_valid("i26-12345"));
    CHECK(!RollNumber::is_valid("i26-0000"));
    CHECK_THROWS(RollNumber("26-1234"), ValidationError);
    const RollNumber roll(" I26-1234 ");
    CHECK_EQ(roll.str(), std::string("i26-1234"));
    CHECK_EQ(roll.batch_year(), 26);
    CHECK_EQ(roll.serial(), 1234);
    CHECK(roll == RollNumber("i26-1234"));
    CHECK(RollNumber("i25-0001") < RollNumber("i26-0001"));
    std::ostringstream out;
    out << roll;
    CHECK_EQ(out.str(), std::string("i26-1234"));
}

TEST("A2/A7 session remembers who is signed in and switches") {
    Session session;
    CHECK(!session.is_logged_in());
    session.log_in(3);
    session.log_in(7);
    CHECK_EQ(session.current_id(), 7);
    CHECK(session.switch_to(3));
    CHECK_EQ(session.current_id(), 3);
    CHECK(!session.switch_to(99));
    session.log_out();
    CHECK_EQ(session.current_id(), 7);  // the other open account takes over
    session.log_in(8);
    session.log_in(9);
    session.log_in(10);                 // list holds at most 3
    CHECK_EQ(session.open_accounts().size(), Session::kMaxOpenAccounts);
    session.forget(10);
    CHECK(!session.is_open(10));
}

TEST("P6 text parser finds hashtags and mentions once") {
    const auto tokens = TextParser::tokenize("Exam week #FAST @ayesha.r! email a@b #fast.");
    int tags = 0;
    int mentions = 0;
    for (const auto& token : tokens) {
        if (token.kind == TextParser::Token::Kind::Hashtag) ++tags;
        if (token.kind == TextParser::Token::Kind::Mention) ++mentions;
    }
    CHECK_EQ(tags, 2);
    CHECK_EQ(mentions, 1);  // "a@b" is not a mention
    const auto unique = TextParser::hashtags("#FAST #fast #exam");
    CHECK_EQ(unique.size(), static_cast<std::size_t>(2));
    CHECK_EQ(unique[0], std::string("fast"));
    CHECK_EQ(TextParser::mentions("hi @Ayesha.R.")[0], std::string("ayesha.r"));
    std::string rebuilt;
    for (const auto& token : tokens) rebuilt += token.text;
    CHECK_EQ(rebuilt, std::string("Exam week #FAST @ayesha.r! email a@b #fast."));
}

TEST("D2 config text round trip and damage detection") {
    Config config;
    config.dark_theme = true;
    config.window_width = 600;
    config.next_ids["post"] = 42;
    std::stringstream text;
    text << config;
    Config loaded;
    text >> loaded;
    CHECK(loaded.dark_theme);
    CHECK_EQ(loaded.window_width, 600);
    CHECK_EQ(loaded.next_id("post"), 42);
    CHECK_EQ(loaded.next_id("missing"), 1);

    std::stringstream damaged("theme=purple\n");
    Config bad;
    CHECK_THROWS(damaged >> bad, FileError);
    std::stringstream no_equals("window_width 600\n");
    CHECK_THROWS(no_equals >> bad, FileError);
}

TEST("C3 picture deep copy, move, crop and resize") {
    Picture original(4, 2);
    original.pixel(3, 1)[0] = 200;
    Picture copy(original);
    copy.pixel(3, 1)[0] = 10;
    CHECK_EQ(static_cast<int>(original.pixel(3, 1)[0]), 200);  // deep copy
    Picture assigned;
    assigned = original;
    CHECK_EQ(static_cast<int>(assigned.pixel(3, 1)[0]), 200);
    CHECK(assigned.data() != original.data());
    Picture moved(std::move(copy));
    CHECK(copy.empty());
    CHECK_EQ(moved.width(), 4);

    const Picture square = original.cropped_square(1.0f);
    CHECK_EQ(square.width(), 2);
    CHECK_EQ(square.height(), 2);
    CHECK_EQ(static_cast<int>(square.pixel(1, 1)[0]), 200);  // slid to the right edge
    CHECK_THROWS(original.cropped(3, 0, 2, 2), std::invalid_argument);
    const Picture big(2000, 1000);
    const Picture limited = big.limited_to(1080);
    CHECK_EQ(limited.width(), 1080);
    CHECK_EQ(limited.height(), 540);
    const Picture round = Picture(10, 10).circle_masked();
    CHECK_EQ(static_cast<int>(round.pixel(0, 0)[3]), 0);
}

TEST("D1 binary helpers round trip and reject damage") {
    std::stringstream data(std::ios::in | std::ios::out | std::ios::binary);
    BinaryIO::write_header(data, 2);
    BinaryIO::write_i32(data, -5);
    BinaryIO::write_string(data, "caption");
    BinaryIO::write_bool(data, true);
    CHECK_EQ(BinaryIO::read_header(data), 2u);
    CHECK_EQ(BinaryIO::read_i32(data), -5);
    CHECK_EQ(BinaryIO::read_string(data), std::string("caption"));
    CHECK(BinaryIO::read_bool(data));
    std::stringstream wrong("NOPE");
    CHECK_THROWS(BinaryIO::read_header(wrong), std::runtime_error);
}

namespace {
struct CountingListener : EventListener {
    int heard = 0;
    void on_event(const AppEvent&) override { ++heard; }
};
} // namespace

TEST("N3 event bus delivers to every listener") {
    EventBus bus;
    CountingListener a;
    CountingListener b;
    bus.subscribe(&a);
    bus.subscribe(&b);
    bus.subscribe(&a);  // no duplicates
    bus.publish(AppEvent(EventType::PostLiked));
    CHECK_EQ(a.heard, 1);
    CHECK_EQ(b.heard, 1);
    bus.unsubscribe(&a);
    bus.publish(AppEvent(EventType::PostLiked));
    CHECK_EQ(a.heard, 1);
    CHECK_EQ(b.heard, 2);
}
