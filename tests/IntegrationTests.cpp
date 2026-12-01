// The integration rules of section 7, one test per rule.

#include "TestFramework.h"
#include "TestWorld.h"

#include "core/PermissionError.h"
#include "models/Chat.h"
#include "models/Comment.h"
#include "models/FollowRequest.h"
#include "models/Group.h"
#include "services/DeletePostAction.h"
#include "services/NewestFirstOrder.h"

TEST("Rule: a deleted post takes its comments, likes, tags and notifications") {
    World world(fresh_dir("rule_delete"));
    Account* owner = world.student("owner1");
    Account* fan = world.student("fan1");
    Post* post = world.text_post(owner->id(), "bye #temp");
    const int id = post->id();
    world.posts.toggle_like(id, fan->id());
    world.posts.add_comment(id, fan->id(), "nice");
    CHECK_EQ(world.notifications.unread_count(owner->id()), 2);
    CHECK_THROWS(world.posts.delete_post(id, fan->id()), PermissionError);

    world.posts.delete_post(id, owner->id());
    CHECK(world.posts.find(id) == nullptr);
    CHECK(world.posts.undo_delete());  // I7: recoverable
    CHECK(world.posts.find(id) != nullptr);

    world.posts.delete_post(id, owner->id());
    world.posts.update(DeletePostAction::kUndoSeconds + 0.1f);
    CHECK(!world.posts.has_pending_delete());
    CHECK_EQ(world.notifications.unread_count(owner->id()), 0);
    CHECK(world.search.posts_with_tag("temp", owner->id()).empty());
}

TEST("Rule: a deleted account takes its posts, comments, follows, chats and memberships") {
    World world(fresh_dir("rule_account"));
    Account* gone = world.student("goner");
    Account* stay = world.student("stayer");
    world.users.follow(stay->id(), gone->id());
    world.users.follow(gone->id(), stay->id());
    Post* theirs = world.text_post(gone->id(), "my post");
    Post* mine = world.text_post(stay->id(), "my post too");
    world.posts.add_comment(mine->id(), gone->id(), "comment from goner");
    world.posts.toggle_like(mine->id(), gone->id());
    world.chats.send_text(world.chats.open_with(gone->id(), stay->id())->id(), gone->id(), "hi");
    Group* group = world.groups.create_study_group(stay->id(), "Squad", "");
    world.groups.add_member(group->id(), stay->id(), "goner");
    const int theirs_id = theirs->id();
    const int gone_id = gone->id();

    world.users.delete_account(gone_id);
    CHECK(world.users.find(gone_id) == nullptr);
    CHECK(world.posts.find(theirs_id) == nullptr);
    CHECK_EQ(mine->comment_count(), 0);
    CHECK_EQ(mine->like_count(), 0);
    CHECK_EQ(stay->follower_count(), 0);  // other people's counts change
    CHECK_EQ(stay->following_count(), 0);
    CHECK(world.chats.chats_for(stay->id()).empty());
    CHECK(!group->is_member(gone_id));
    CHECK_EQ(world.notifications.unread_count(stay->id()), 0);
}

TEST("Rule: a block hides both people from feed, search, explore, chats and notifications") {
    World world(fresh_dir("rule_block"));
    Account* a = world.student("blk1");
    Account* b = world.student("blk2");
    world.users.follow(a->id(), b->id());
    world.users.follow(b->id(), a->id());
    Post* post = world.text_post(b->id(), "hello");
    world.posts.toggle_like(post->id(), a->id());
    Chat* chat = world.chats.open_with(a->id(), b->id());
    world.chats.send_text(chat->id(), a->id(), "hey");

    world.users.block(a->id(), b->id());
    CHECK(!a->is_following(b->id()));  // any follow between them ends
    CHECK(!b->is_following(a->id()));
    const NewestFirstOrder newest;
    CHECK(world.posts.home_feed(a->id(), newest).empty());
    CHECK(world.posts.explore(a->id()).empty());
    CHECK(world.search.find_people("blk2", a->id()).empty());
    CHECK(world.search.find_people("blk1", b->id()).empty());
    CHECK(world.chats.chats_for(a->id()).empty());
    CHECK_EQ(world.notifications.unread_count(b->id()), 0);
    CHECK_THROWS(world.chats.open_with(b->id(), a->id()), PermissionError);
    CHECK_THROWS(world.users.follow(b->id(), a->id()), PermissionError);
}

TEST("Rule: a private account is checked by feed, explore, search, profile alike") {
    World world(fresh_dir("rule_private"));
    Account* viewer = world.student("pv1");
    Account* owner = world.student("pv2");
    world.users.set_private(owner->id(), true);
    world.text_post(owner->id(), "hidden #secretword");
    const NewestFirstOrder newest;
    CHECK(world.posts.explore(viewer->id()).empty());
    CHECK(world.search.find_posts("hidden", viewer->id()).empty());
    CHECK(world.search.posts_with_tag("secretword", viewer->id()).empty());
    CHECK_EQ(world.posts.profile_of(owner->id(), viewer->id()).post_count(), 0);
    CHECK_EQ(world.posts.profile_of(owner->id(), owner->id()).post_count(), 1);
    // The person is still findable by name; only the content is hidden.
    CHECK_EQ(world.search.find_people("pv2", viewer->id()).size(), static_cast<std::size_t>(1));
}

TEST("Rule: like, comment and follow create a notification and a log line each") {
    World world(fresh_dir("rule_notify"));
    Account* a = world.student("nt1");
    Account* b = world.student("nt2");
    Post* post = world.text_post(a->id(), "post");
    const std::size_t before = world.files.read_log().size();
    world.posts.toggle_like(post->id(), b->id());
    world.posts.add_comment(post->id(), b->id(), "hi");
    world.users.follow(b->id(), a->id());
    CHECK_EQ(world.notifications.unread_count(a->id()), 3);
    CHECK_EQ(world.files.read_log().size(), before + 3);
}

TEST("Rule: an accepted follow request changes counts, feed and notifications together") {
    World world(fresh_dir("rule_request"));
    Account* a = world.student("rq1");
    Account* b = world.student("rq2");
    world.users.set_private(b->id(), true);
    world.text_post(b->id(), "for followers");
    world.users.follow(a->id(), b->id());
    const NewestFirstOrder newest;
    CHECK(world.posts.home_feed(a->id(), newest).empty());
    const auto requests = world.users.pending_requests_for(b->id());
    CHECK_THROWS(world.users.accept_request(requests[0]->id(), a->id()), PermissionError);
    world.users.accept_request(requests[0]->id(), b->id());
    CHECK_EQ(b->follower_count(), 1);
    CHECK_EQ(world.posts.home_feed(a->id(), newest).size(), static_cast<std::size_t>(1));
    CHECK_EQ(world.notifications.unread_count(a->id()), 1);
    CHECK(requests[0]->state() == FollowRequest::State::Accepted);
}

TEST("Rule: a published notice is pinned for everyone and raises one notification each") {
    World world(fresh_dir("rule_notice"));
    Account* prof = world.users.sign_up_faculty("drkhan", "Dr Khan", "secret1", "CS");
    Account* s1 = world.student("ns1");
    Account* s2 = world.student("ns2");
    PostDraft draft;
    draft.type = PostType::Notice;
    draft.title = "Quiz moved";
    draft.caption = "Now on Friday";
    world.posts.create_post(draft, prof->id());
    CHECK_EQ(world.notifications.unread_count(s1->id()), 1);
    CHECK_EQ(world.notifications.unread_count(s2->id()), 1);
    CHECK_EQ(world.notifications.unread_count(prof->id()), 0);
    CHECK_EQ(world.posts.notices(s1->id()).size(), static_cast<std::size_t>(1));
    CHECK_EQ(world.posts.notices(s2->id()).size(), static_cast<std::size_t>(1));
    draft.title = "Fake";
    CHECK_THROWS(world.posts.create_post(draft, s1->id()), PermissionError);
}

TEST("Rule: every change marks its manager changed so it is saved") {
    World world(fresh_dir("rule_changed"));
    world.save_all();
    CHECK(!world.users.is_changed());
    CHECK(!world.posts.is_changed());
    Account* a = world.student("chg");
    CHECK(world.users.is_changed());
    world.text_post(a->id(), "x");
    CHECK(world.posts.is_changed());
    CHECK(world.search.is_changed());
    world.save_all();
    CHECK(!world.posts.is_changed());
    const int revision = world.posts.revision();
    world.posts.toggle_like(world.posts.all().front()->id(), a->id());
    CHECK(world.posts.revision() > revision);
}
