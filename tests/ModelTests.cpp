// Tests for src/models: accounts (A1, A3-A5, R2, R4, R6, X8), posts (P1-P5, X2,
// X4), comments and likes (I1-I3), messages (M1, M3), groups (X5, X6), badges
// (X8), profiles (R1, D5) and filters (C4).

#include "TestFramework.h"

#include "core/PermissionError.h"
#include "core/Picture.h"
#include "core/ValidationError.h"
#include "models/AdminAccount.h"
#include "models/BotAccount.h"
#include "models/CarouselPost.h"
#include "models/Chat.h"
#include "models/Comment.h"
#include "models/FacultyAccount.h"
#include "models/FilterChain.h"
#include "models/FirstPostBadge.h"
#include "models/FollowRequest.h"
#include "models/GrayscaleFilter.h"
#include "models/Group.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/PostDraft.h"
#include "models/PostFactory.h"
#include "models/Profile.h"
#include "models/SocietyAccount.h"
#include "models/StreakBadge.h"
#include "models/StudentAccount.h"
#include "models/TextMessage.h"
#include "models/TextPost.h"

#include <sstream>

namespace {
StudentAccount student(const std::string& name, const std::string& roll) {
    return StudentAccount(name, "Name " + name, "secret1", RollNumber(roll));
}
} // namespace

TEST("A1 accounts reject bad sign-up data") {
    CHECK_THROWS(StudentAccount("", "A", "secret1", RollNumber("i26-0001")), ValidationError);
    CHECK_THROWS(StudentAccount("ab", "A", "secret1", RollNumber("i26-0001")), ValidationError);
    CHECK_THROWS(StudentAccount("1abc", "A", "secret1", RollNumber("i26-0001")), ValidationError);
    CHECK_THROWS(StudentAccount("good_name", "", "secret1", RollNumber("i26-0001")), ValidationError);
    CHECK_THROWS(StudentAccount("good_name", "A", "12345", RollNumber("i26-0001")), ValidationError);
    CHECK_THROWS(StudentAccount("good_name", "A", "secret1", RollNumber()), ValidationError);
    StudentAccount ok("Good.Name", "  Ayesha  ", "secret1", RollNumber("i26-0001"));
    CHECK_EQ(ok.username(), std::string("good.name"));  // normalised
    CHECK_EQ(ok.display_name(), std::string("Ayesha"));
    CHECK(ok.check_password("secret1"));
    CHECK(!ok.check_password("secret2"));
}

TEST("A3/P5 account types answer permissions polymorphically") {
    StudentAccount s = student("stud1", "i26-0002");
    FacultyAccount f("prof1", "Dr Prof", "secret1", "Computer Science");
    SocietyAccount soc("robotics1", "Robotics", "secret1", "We build robots");
    AdminAccount admin("admin1", "Admin", "secret1");
    BotAccount bot("bot1", "Bot", "secret1");
    const Account* all[] = {&s, &f, &soc, &admin, &bot};
    int notice_posters = 0;
    for (const Account* account : all) {
        if (account->can_post_notice()) ++notice_posters;
    }
    CHECK_EQ(notice_posters, 3);
    CHECK(!s.can_delete_post(f.id()));
    CHECK(s.can_delete_post(s.id()));
    CHECK(admin.can_delete_post(s.id()));
    CHECK(bot.is_bot());
    CHECK_EQ(s.badge(), std::string("Student"));
    CHECK_EQ(s.subtitle(), std::string("i26-0002"));
    CHECK(!bot.reply_to("hello").empty());
}

TEST("A4 validated setters keep the account consistent") {
    StudentAccount s = student("editme", "i26-0003");
    s.set_display_name("New Name");
    CHECK_EQ(s.display_name(), std::string("New Name"));
    CHECK_THROWS(s.set_display_name("   "), ValidationError);
    CHECK_EQ(s.display_name(), std::string("New Name"));
    CHECK_THROWS(s.set_bio(std::string(151, 'x')), ValidationError);
    s.change_password("secret1", "better1");
    CHECK(s.check_password("better1"));
    CHECK_THROWS(s.change_password("wrong", "better2"), ValidationError);
}

TEST("R2 follow updates both sides in one call; A5 private visibility") {
    StudentAccount a = student("followa", "i26-0004");
    StudentAccount b = student("followb", "i26-0005");
    Account::follow(a, b);
    CHECK(a.is_following(b.id()));
    CHECK(b.is_followed_by(a.id()));
    CHECK_EQ(b.follower_count(), 1);
    CHECK_THROWS(Account::follow(a, a), ValidationError);
    b.set_private(true);
    StudentAccount c = student("followc", "i26-0006");
    CHECK(b.content_visible_to(&a));   // approved follower
    CHECK(!b.content_visible_to(&c));  // stranger
    CHECK(b.content_visible_to(&b));   // self
    Account::unfollow(a, b);
    CHECK_EQ(b.follower_count(), 0);
    CHECK_EQ(a.following_count(), 0);
}

TEST("R4 block ends follows and hides both ways; mute and restrict") {
    StudentAccount a = student("blocka", "i26-0007");
    StudentAccount b = student("blockb", "i26-0008");
    Account::follow(a, b);
    Account::follow(b, a);
    Account::block(a, b);
    CHECK_EQ(a.follower_count(), 0);
    CHECK_EQ(b.follower_count(), 0);
    CHECK(a.is_hidden_from(&b));
    CHECK(b.is_hidden_from(&a));
    CHECK(!b.content_visible_to(&a));
    CHECK_THROWS(Account::follow(b, a), PermissionError);
    Account::unblock(a, b);
    CHECK(!a.is_hidden_from(&b));
    a.set_muted(b.id(), true);
    CHECK(a.has_muted(b.id()));
    a.set_restricted(b.id(), true);
    CHECK(a.has_restricted(b.id()));
}

TEST("R6 follow requests move only Pending -> Accepted/Declined") {
    FollowRequest request(1, 2, Time(100));
    CHECK(request.is_pending());
    request.accept();
    CHECK(request.state() == FollowRequest::State::Accepted);
    CHECK_THROWS(request.decline(), ValidationError);
    FollowRequest other(1, 3, Time(100));
    other.decline();
    CHECK_THROWS(other.accept(), ValidationError);
    CHECK_THROWS(FollowRequest(4, 4, Time(1)), ValidationError);
}

TEST("X8 streak counts consecutive posting days") {
    StudentAccount a = student("streaky", "i26-0009");
    const Time day1(1700000000);
    a.record_post(day1);
    a.record_post(day1 + 60);              // same day, no change
    a.record_post(day1 + Time::kDay);
    a.record_post(day1 + 2 * Time::kDay);
    CHECK_EQ(a.best_streak(), 3);
    CHECK_EQ(a.current_streak(day1 + 2 * Time::kDay), 3);
    CHECK_EQ(a.current_streak(day1 + 5 * Time::kDay), 0);  // broken
    a.record_post(day1 + 6 * Time::kDay);
    CHECK_EQ(a.current_streak(day1 + 6 * Time::kDay), 1);
    CHECK_EQ(a.best_streak(), 3);
}

TEST("P1-P4 every post kind validates itself") {
    PhotoPost photo(1, Time(10), "Sunset #campus", "posts/a.png");
    CHECK(photo.type() == PostType::Photo);
    CHECK_THROWS(PhotoPost(1, Time(10), "x", ""), ValidationError);
    CHECK_THROWS(PhotoPost(1, Time(10), std::string(201, 'x'), "posts/a.png"), ValidationError);

    TextPost text(1, Time(10), std::string(250, 'x'));
    CHECK_THROWS(TextPost(1, Time(10), ""), ValidationError);
    CHECK_THROWS(TextPost(1, Time(10), std::string(281, 'x')), ValidationError);
    CHECK_THROWS(text.set_caption(std::string(281, 'y')), ValidationError);

    CarouselPost carousel(1, Time(10), "trip", {"posts/1.png", "posts/2.png", "posts/3.png"});
    CHECK_EQ(carousel.count(), static_cast<std::size_t>(3));
    CHECK_EQ(carousel[1], std::string("posts/2.png"));
    CHECK_THROWS(carousel[3], std::out_of_range);
    CHECK_THROWS(CarouselPost(1, Time(1), "", std::vector<std::string>(6, "p.png")), ValidationError);

    PollPost poll(1, Time(10), "Best cafe?", {"Cafe A", "Cafe B", ""});
    CHECK_EQ(poll.option_count(), static_cast<std::size_t>(2));  // blanks ignored
    CHECK(poll.vote(5, 0));
    CHECK(!poll.vote(5, 1));  // one vote per user
    CHECK_EQ(poll.votes_for(0), 1);
    CHECK_EQ(poll.voted_option(5), 0);
    CHECK_THROWS(poll.vote(6, 7), std::out_of_range);
    CHECK_THROWS(PollPost(1, Time(1), "Q", {"only one"}), ValidationError);
    CHECK_THROWS(PollPost(1, Time(1), "Q", {"same", "SAME"}), ValidationError);
    poll.forget_user(5);
    CHECK_EQ(poll.total_votes(), 0);
}

TEST("C1/X2 the factory builds kinds and asks the account about notices") {
    StudentAccount s = student("factorys", "i26-0010");
    FacultyAccount f("factoryf", "Dr F", "secret1", "EE");
    PostDraft draft;
    draft.type = PostType::Notice;
    draft.title = "Midterms";
    draft.caption = "Schedule is out";
    CHECK_THROWS(PostFactory::create(draft, s, Time(5)), PermissionError);
    Post* notice = PostFactory::create(draft, f, Time(5));
    CHECK(notice->is_pinned());
    CHECK(notice->type() == PostType::Notice);
    delete notice;

    draft.type = PostType::Photo;
    CHECK_THROWS(PostFactory::create(draft, s, Time(5)), ValidationError);  // no picture
    draft.images = {"posts/x.png"};
    Post* photo = PostFactory::create(draft, s, Time(5));
    CHECK_EQ(photo->kind_label(), std::string("Photo"));
    delete photo;
    CHECK_THROWS(PostFactory::create(99), std::runtime_error);
}

TEST("X4 lost and found moves Open -> Claimed by the poster only") {
    LostFoundPost item(3, Time(10), "Blue water bottle", "Library 2nd floor", false, "Has stickers");
    CHECK(item.is_open());
    CHECK_THROWS(item.claim(4), PermissionError);
    item.claim(3);
    CHECK(!item.is_open());
    CHECK_THROWS(item.claim(3), ValidationError);
    CHECK_THROWS(LostFoundPost(3, Time(1), "", "x", true, ""), ValidationError);
}

TEST("I1/I2/I3 likes stay consistent and comments nest") {
    TextPost post(1, Time(10), "hello");
    CHECK(post.toggle_like(7));
    CHECK_EQ(post.like_count(), 1);
    CHECK(!post.toggle_like(7));
    CHECK_EQ(post.like_count(), 0);

    auto* top = new Comment(post.id(), 2, "first", Time(11));
    post.add_comment(top);
    auto* reply = new Comment(post.id(), 3, "reply", Time(12));
    top->add_reply(reply);
    auto* deeper = new Comment(post.id(), 4, "deeper", Time(13));
    reply->add_reply(deeper);
    CHECK_EQ(post.comment_count(), 3);
    CHECK(post.find_comment(deeper->id()) == deeper);
    CHECK(deeper->toggle_like(9));
    CHECK_EQ(deeper->like_count(), 1);
    CHECK(post.remove_comment(reply->id()));  // removes reply and its child
    CHECK_EQ(post.comment_count(), 1);
    CHECK_THROWS(Comment(post.id(), 2, "   ", Time(1)), ValidationError);
    auto* other = new Comment(post.id() + 1000, 2, "x", Time(1));
    CHECK_THROWS(post.add_comment(other), std::invalid_argument);
    delete other;
}

TEST("D1 posts and comment trees save and load themselves") {
    PollPost poll(1, Time(10), "Q?", {"A", "B"});
    poll.vote(3, 1);
    poll.toggle_like(4);
    std::stringstream data(std::ios::in | std::ios::out | std::ios::binary);
    poll.write(data);
    Post* loaded = PostFactory::create(static_cast<std::uint8_t>(PostType::Poll));
    loaded->read(data);
    auto* copy = dynamic_cast<PollPost*>(loaded);
    CHECK(copy != nullptr);
    CHECK_EQ(copy->id(), poll.id());
    CHECK_EQ(copy->votes_for(1), 1);
    CHECK(copy->is_liked_by(4));
    delete loaded;

    Comment top(1, 2, "top", Time(5));
    top.add_reply(new Comment(1, 3, "child", Time(6)));
    std::stringstream tree(std::ios::in | std::ios::out | std::ios::binary);
    top.write(tree);
    Comment read_back;
    read_back.read(tree);
    CHECK_EQ(read_back.thread_size(), 2);
    CHECK_EQ(read_back.replies()[0]->text(), std::string("child"));
}

TEST("M1/M3 chat summary, unread count and delivery states") {
    Chat chat(1, 2, Time(10));
    chat.add(new TextMessage(chat.id(), 1, Time(11), "hi there"));
    chat.add(new TextMessage(chat.id(), 1, Time(12), "are you coming?"));
    CHECK_EQ(chat.unread_for(2), 2);
    CHECK_EQ(chat.unread_for(1), 0);
    CHECK_EQ(chat.summary_for(1), std::string("You: are you coming?"));
    CHECK_EQ(chat.summary_for(2), std::string("are you coming?"));
    CHECK_EQ(chat.messages()[0]->status().label(), std::string("Sent"));
    chat.mark_delivered_older_than(Time(11));
    CHECK_EQ(chat.messages()[0]->status().label(), std::string("Delivered"));
    CHECK_EQ(chat.messages()[1]->status().label(), std::string("Sent"));
    CHECK_EQ(chat.mark_seen_by(2), 2);
    CHECK_EQ(chat.unread_for(2), 0);
    CHECK(!chat.messages()[0]->mark_delivered());  // never moves backwards
    CHECK_THROWS(chat.add(new TextMessage(chat.id() + 99, 1, Time(1), "x")), std::invalid_argument);
}

TEST("X5/X6 group roles carry the permissions") {
    Group study(GroupKind::Study, "OOP squad", "viva prep", 1);
    CHECK(study.role_of(1).can_change_roles());
    CHECK_THROWS(study.join(2), PermissionError);  // private
    study.add_member(1, 2);
    CHECK(study.role_of(2).can_post());
    CHECK(!study.role_of(2).can_delete_any_post());
    CHECK_THROWS(study.add_member(2, 3), PermissionError);
    study.set_role(1, 2, GroupRole::Kind::Moderator);
    CHECK(study.role_of(2).can_delete_any_post());
    study.add_member(2, 3);
    CHECK_THROWS(study.set_role(2, 3, GroupRole::Kind::Moderator), PermissionError);
    CHECK_THROWS(study.leave(1), PermissionError);
    CHECK(!study.role_of(9).can_view());

    Group society(GroupKind::Society, "Robotics", "", 50, 50);
    society.join(7);
    society.join(7);
    CHECK_EQ(society.member_count(), 2);
    society.leave(7);
    CHECK(!society.is_member(7));
}

TEST("R1/X8/D5 profile counts, badges and the export summary") {
    StudentAccount a = student("profiled", "i26-0011");
    PhotoPost p1(a.id(), Time(100), "one", "posts/1.png");
    TextPost p2(a.id(), Time(200), "two");
    p1.toggle_like(5);
    p1.toggle_like(6);
    p2.toggle_like(5);
    const Profile profile(a, {&p1, &p2});
    CHECK_EQ(profile.post_count(), 2);
    CHECK_EQ(profile.total_likes(), 3);
    FirstPostBadge first;
    StreakBadge streak(3);
    CHECK(first.is_earned(profile));
    CHECK(!streak.is_earned(profile));
    std::ostringstream out;
    out << profile;
    CHECK(out.str().find("@profiled") != std::string::npos);
    CHECK(out.str().find("Likes received:    3") != std::string::npos);
}

TEST("C4 filters are functors and chain without touching the original") {
    Picture picture(2, 1);
    picture.pixel(0, 0)[0] = 200;
    picture.pixel(0, 0)[1] = 50;
    picture.pixel(0, 0)[2] = 50;
    FilterChain chain;
    chain.grayscale(1.0f).brightness(0.1f);  // method chaining through *this
    CHECK_EQ(chain.size(), static_cast<std::size_t>(2));
    const Picture result = chain.apply(picture);
    CHECK_EQ(static_cast<int>(picture.pixel(0, 0)[0]), 200);  // original untouched
    CHECK_EQ(static_cast<int>(result.pixel(0, 0)[0]), static_cast<int>(result.pixel(0, 0)[1]));
    FilterChain copy(chain);  // deep copy clones the filters
    copy[0].set_strength(0.0f);
    CHECK(chain[0].strength() > 0.9f);
    GrayscaleFilter filter;
    filter(picture);  // called like a function
    CHECK_EQ(static_cast<int>(picture.pixel(0, 0)[0]), static_cast<int>(picture.pixel(0, 0)[2]));
    chain.remove_at(0);
    CHECK_EQ(chain.size(), static_cast<std::size_t>(1));
}
