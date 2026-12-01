// Tests for the managers in src/services: accounts, posts, chats,
// notifications, search, groups, badges, images and files.

#include "TestFramework.h"
#include "TestWorld.h"

#include "core/FileError.h"
#include "core/PermissionError.h"
#include "core/Picture.h"
#include "core/ValidationError.h"
#include "models/AdminAccount.h"
#include "models/BotAccount.h"
#include "models/Chat.h"
#include "models/Comment.h"
#include "models/Group.h"
#include "models/Message.h"
#include "models/Notification.h"
#include "models/PollPost.h"
#include "services/BadgeCatalog.h"
#include "services/FollowingOnlyOrder.h"
#include "services/MostLikedOrder.h"
#include "services/NewestFirstOrder.h"

#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

TEST("A1/A2/X1 sign up refuses duplicates; log in checks the hash") {
    World world(fresh_dir("signup"));
    StudentAccount* ayesha = world.users.sign_up_student("ayesha", "Ayesha", "secret1", "i26-1234");
    CHECK(ayesha != nullptr);
    CHECK_THROWS(world.users.sign_up_student("Ayesha", "Other", "secret1", "i26-9999"), ValidationError);
    CHECK_THROWS(world.users.sign_up_student("other", "Other", "secret1", "i26-1234"), ValidationError);
    CHECK_THROWS(world.users.sign_up_student("other", "Other", "secret1", "bad-roll"), ValidationError);
    CHECK(world.users.log_in("AYESHA", "secret1") == ayesha);
    CHECK_THROWS(world.users.log_in("ayesha", "wrong"), ValidationError);
    CHECK_THROWS(world.users.log_in("nobody", "secret1"), ValidationError);
}

TEST("F1/F4 home feed: followed posts, ordered by a swappable functor") {
    World world(fresh_dir("feed"));
    Account* me = world.student("me1");
    Account* friend1 = world.student("friend1");
    Account* stranger = world.student("stranger1");
    world.users.follow(me->id(), friend1->id());
    Post* old_post = world.text_post(friend1->id(), "older");
    world.text_post(me->id(), "mine");
    world.text_post(stranger->id(), "not followed");
    world.posts.toggle_like(old_post->id(), me->id());

    const NewestFirstOrder newest;
    const MostLikedOrder liked;
    const FollowingOnlyOrder following;
    CHECK_EQ(world.posts.home_feed(me->id(), newest).size(), static_cast<std::size_t>(2));
    CHECK(world.posts.home_feed(me->id(), liked).front() == old_post);
    const auto only = world.posts.home_feed(me->id(), following);
    CHECK_EQ(only.size(), static_cast<std::size_t>(1));
    CHECK(only.front() == old_post);
    world.users.set_muted(me->id(), friend1->id(), true);
    CHECK_EQ(world.posts.home_feed(me->id(), newest).size(), static_cast<std::size_t>(1));
}

TEST("F2 explore shows public posts and skips private ones") {
    World world(fresh_dir("explore"));
    Account* me = world.student("ex1");
    Account* pub = world.student("ex2");
    Account* priv = world.student("ex3");
    world.users.set_private(priv->id(), true);
    world.text_post(pub->id(), "public");
    world.text_post(priv->id(), "private");
    CHECK_EQ(world.posts.explore(me->id()).size(), static_cast<std::size_t>(1));
}

TEST("P5 admins may delete any post; only authors edit captions") {
    World world(fresh_dir("admin"));
    Account* author = world.student("auth1");
    Account* admin = world.users.add(new AdminAccount("admin9", "Admin", "secret1"));
    Post* post = world.text_post(author->id(), "rules");
    CHECK_THROWS(world.posts.edit_caption(post->id(), admin->id(), "x"), PermissionError);
    world.posts.edit_caption(post->id(), author->id(), "rules v2");
    CHECK_EQ(post->caption(), std::string("rules v2"));
    const int id = post->id();
    world.posts.delete_post(id, admin->id());
    world.posts.commit_pending();
    CHECK(world.posts.find(id) == nullptr);
}

TEST("I2/I3 comments, replies and comment likes through the manager") {
    World world(fresh_dir("comments"));
    Account* owner = world.student("cown");
    Account* other = world.student("cother");
    Account* viewer = world.student("cview");
    Post* post = world.text_post(owner->id(), "discuss");
    Comment* top = world.posts.add_comment(post->id(), other->id(), "first!");
    Comment* reply = world.posts.add_comment(post->id(), owner->id(), "thanks", top->id());
    CHECK_EQ(post->comment_count(), 2);
    CHECK_EQ(world.notifications.unread_count(other->id()), 1);  // reply notification
    CHECK(world.posts.toggle_comment_like(post->id(), reply->id(), other->id()));
    CHECK_EQ(reply->like_count(), 1);
    CHECK_THROWS(world.posts.add_comment(post->id(), other->id(), "x", 99999), ValidationError);
    CHECK_THROWS(world.posts.delete_comment(post->id(), reply->id(), viewer->id()), PermissionError);
    world.posts.delete_comment(post->id(), top->id(), other->id());
    CHECK_EQ(post->comment_count(), 0);
}

TEST("M2/M3/M6 chat delivery states and the practice partner") {
    World world(fresh_dir("chat"));
    Account* me = world.student("chatme");
    world.users.add(new BotAccount("fastbot", "FASTbot", "botsecret"));
    BotAccount* bot = world.users.bot();
    CHECK(bot != nullptr);
    Chat* chat = world.chats.open_with(me->id(), bot->id());
    CHECK(world.chats.open_with(bot->id(), me->id()) == chat);  // one chat per pair
    world.chats.send_text(chat->id(), me->id(), "hello bot");
    CHECK_EQ(chat->messages().back()->status().label(), std::string("Sent"));
    world.chats.update(ChatManager::kBotSeenDelay + 0.1f);
    CHECK(chat->messages()[0]->status().is_seen());
    world.chats.update(ChatManager::kBotReplyDelay);
    CHECK_EQ(chat->messages().size(), static_cast<std::size_t>(2));
    CHECK_EQ(chat->messages().back()->sender_id(), bot->id());
    CHECK_EQ(world.chats.unread_total(me->id()), 1);
    world.chats.mark_seen(chat->id(), me->id());
    CHECK_EQ(world.chats.unread_total(me->id()), 0);
    CHECK_THROWS(world.chats.send_text(chat->id(), me->id(), "   "), ValidationError);
}

TEST("M6 following the bot gets a follow back") {
    World world(fresh_dir("botfollow"));
    Account* me = world.student("botfan");
    Account* bot = world.users.add(new BotAccount("bot2", "Bot", "botsecret"));
    world.users.follow(me->id(), bot->id());
    CHECK(bot->is_following(me->id()));
    CHECK_EQ(world.notifications.unread_count(me->id()), 1);
}

TEST("N2 read state: count and list always change together") {
    World world(fresh_dir("readstate"));
    Account* a = world.student("rs1");
    Account* b = world.student("rs2");
    Post* post = world.text_post(a->id(), "x");
    world.posts.toggle_like(post->id(), b->id());
    world.posts.add_comment(post->id(), b->id(), "y");
    world.users.follow(b->id(), a->id());
    CHECK_EQ(world.notifications.unread_count(a->id()), 3);
    const auto list = world.notifications.for_user(a->id());
    CHECK_EQ(list.size(), static_cast<std::size_t>(3));
    world.notifications.mark_read(list[0]->id());
    world.notifications.mark_read(list[0]->id());  // twice changes nothing
    CHECK_EQ(world.notifications.unread_count(a->id()), 2);
    world.notifications.mark_all_read(a->id());
    CHECK_EQ(world.notifications.unread_count(a->id()), 0);
    world.notifications.clear(a->id());
    CHECK(world.notifications.for_user(a->id()).empty());
    world.posts.toggle_like(post->id(), a->id());  // own like: no notification
    CHECK_EQ(world.notifications.unread_count(a->id()), 0);
}

TEST("X4 lost and found through the manager") {
    World world(fresh_dir("lost"));
    Account* poster = world.student("lf1");
    Account* other = world.student("lf2");
    PostDraft draft;
    draft.type = PostType::LostFound;
    draft.item = "Calculator";
    draft.place = "C-block";
    draft.found = true;
    Post* item = world.posts.create_post(draft, poster->id());
    CHECK_THROWS(world.posts.claim(item->id(), other->id()), PermissionError);
    world.posts.claim(item->id(), poster->id());
    CHECK_THROWS(world.posts.claim(item->id(), poster->id()), ValidationError);
    CHECK_EQ(world.posts.lost_and_found(other->id()).size(), static_cast<std::size_t>(1));
}

TEST("P4 poll votes through the manager") {
    World world(fresh_dir("poll"));
    Account* a = world.student("poll1");
    Account* b = world.student("poll2");
    PostDraft draft;
    draft.type = PostType::Poll;
    draft.caption = "Lunch?";
    draft.options = {"Biryani", "Burger"};
    Post* poll = world.posts.create_post(draft, a->id());
    CHECK(world.posts.vote(poll->id(), b->id(), 1));
    CHECK(!world.posts.vote(poll->id(), b->id(), 0));
    CHECK_EQ(dynamic_cast<PollPost*>(poll)->votes_for(1), 1);
}

TEST("Q1/Q2 search people, posts and tags") {
    World world(fresh_dir("search"));
    Account* me = world.student("searcher");
    world.users.sign_up_student("hamza.k", "Hamza Khan", "secret1", "i25-0456");
    world.users.sign_up_student("khadija", "Khadija", "secret1", "l24-7788");
    world.text_post(me->id(), "Robotics demo #robotics #FAST");
    world.text_post(me->id(), "Exam week #fast");
    const auto people = world.search.find_people("ha", me->id());
    CHECK_EQ(people.size(), static_cast<std::size_t>(2));
    CHECK_EQ(people.front().account()->username(), std::string("hamza.k"));  // prefix beats contains
    CHECK_EQ(world.search.find_people("i25-0456", me->id()).size(), static_cast<std::size_t>(1));
    CHECK_EQ(world.search.find_posts("exam", me->id()).size(), static_cast<std::size_t>(1));
    CHECK_EQ(world.search.posts_with_tag("#FAST", me->id()).size(), static_cast<std::size_t>(2));
    CHECK_EQ(world.search.top_tags(1).front().first, std::string("fast"));
    CHECK_EQ(world.search.find_tags("rob").size(), static_cast<std::size_t>(1));
}

TEST("X5/X6 societies get a group; study groups keep roles") {
    World world(fresh_dir("groups"));
    Account* society = world.users.sign_up_society("robotics", "Robotics Society", "secret1", "Robots");
    Account* s1 = world.student("gm1");
    Account* s2 = world.student("gm2");
    Group* club = world.groups.society_group(society->id());
    CHECK(club != nullptr);
    world.groups.join(club->id(), s1->id());
    CHECK_EQ(club->member_count(), 2);
    Group* study = world.groups.create_study_group(s1->id(), "DSA prep", "trees");
    const int study_id = study->id();
    CHECK_THROWS(world.groups.join(study_id, s2->id()), PermissionError);
    world.groups.add_member(study_id, s1->id(), "gm2");
    CHECK_EQ(world.groups.study_groups_for(s2->id()).size(), static_cast<std::size_t>(1));
    CHECK_THROWS(world.groups.add_member(study_id, s2->id(), "robotics"), PermissionError);
    Post* group_post = world.text_post(s2->id(), "group only", study_id);
    CHECK(!world.posts.can_view(*group_post, s1->id()));  // never in public feeds
    CHECK_EQ(world.posts.group_feed(study_id).size(), static_cast<std::size_t>(1));
    world.groups.delete_group(study_id, s1->id());
    CHECK(world.posts.group_feed(study_id).empty());
}

TEST("X8 badges come from the catalog, each deciding for itself") {
    World world(fresh_dir("badges"));
    Account* a = world.student("badger");
    BadgeCatalog catalog;
    CHECK(catalog.earned(world.posts.profile_of(a->id(), a->id())).empty());
    world.text_post(a->id(), "first!");
    CHECK_EQ(catalog.earned(world.posts.profile_of(a->id(), a->id())).size(),
             static_cast<std::size_t>(1));
    CHECK_EQ(a->best_streak(), 1);
}

TEST("C2 image store saves pictures and only deletes its own") {
    const std::string dir = fresh_dir("images");
    ImageStore store(dir + "/images");
    store.ensure_folders();
    Picture picture(8, 8);
    const std::string name = store.save_picture(picture, "posts", "p_test");
    CHECK_EQ(name, std::string("posts/p_test.png"));
    CHECK(store.exists(name));
    CHECK_EQ(store.save_picture(picture, "posts", "p_test"), std::string("posts/p_test_2.png"));
    CHECK_EQ(store.load_picture(store.path_of(name)).width(), 8);
    CHECK_EQ(store.list("posts").size(), static_cast<std::size_t>(2));
    store.delete_file(name);
    CHECK(!store.exists(name));
    const std::string library = store.save_picture(picture, "art", "keep");
    store.delete_file(library);  // artwork is never deleted
    CHECK(store.exists(library));
    CHECK_THROWS(store.load_picture(dir + "/missing.png"), FileError);
}

TEST("D1/D2/D5 everything survives a restart; exports are readable text") {
    const std::string dir = fresh_dir("restart");
    int me_id = 0;
    int post_id = 0;
    {
        World world(dir);
        Account* me = world.student("persist");
        Account* other = world.users.sign_up_faculty("persistf", "Dr P", "secret1", "Math");
        Account* pest = world.users.sign_up_student("pest", "Pest", "secret1", "i20-0001");
        me_id = me->id();
        world.users.follow(me->id(), other->id());
        world.users.set_private(other->id(), true);
        world.users.block(other->id(), pest->id());
        Post* post = world.text_post(me->id(), "saved #persist");
        post_id = post->id();
        Comment* top = world.posts.add_comment(post_id, other->id(), "comment");
        world.posts.add_comment(post_id, me->id(), "reply", top->id());
        world.posts.toggle_like(post_id, other->id());
        world.chats.send_text(world.chats.open_with(me->id(), other->id())->id(), me->id(), "hello");
        world.groups.create_study_group(me->id(), "Saved group", "");
        world.save_all();
        const std::string path = world.files.export_profile(world.posts.profile_of(me_id, me_id));
        std::ifstream exported(path);
        std::string first_line;
        std::getline(exported, first_line);
        CHECK_EQ(first_line, std::string("FASTagram profile summary"));
    }
    World world(dir);
    world.load_all();
    Account* me = world.users.find(me_id);
    CHECK(me != nullptr && me->check_password("secret1"));
    CHECK(me != nullptr && me->following_count() == 1);
    Account* other = world.users.find_by_username("persistf");
    Account* pest = world.users.find_by_username("pest");
    CHECK(other != nullptr && other->is_private());
    CHECK(other != nullptr && pest != nullptr && other->has_blocked(pest->id()));
    Post* post = world.posts.find(post_id);
    CHECK(post != nullptr && post->comment_count() == 2);
    CHECK(post != nullptr && post->like_count() == 1);
    CHECK_EQ(world.chats.chats_for(me_id).size(), static_cast<std::size_t>(1));
    CHECK_EQ(world.groups.study_groups_for(me_id).size(), static_cast<std::size_t>(1));
    CHECK(other != nullptr && world.notifications.unread_count(other->id()) > 0);
    CHECK_EQ(world.search.posts_with_tag("persist", me_id).size(), static_cast<std::size_t>(1));
    CHECK(world.text_post(me_id, "after restart")->id() > post_id);  // Ids continue
    std::ifstream index(world.files.path_of("users_index.txt"));
    std::string header;
    std::string line;
    std::getline(index, header);
    std::getline(index, line);
    CHECK(line.find("persist ") == 0);
}

TEST("D3 damaged files raise a clear FileError; tags.txt rebuilds itself") {
    const std::string dir = fresh_dir("damaged");
    {
        World world(dir);
        Account* me = world.student("dmg");
        world.text_post(me->id(), "tagged #rebuild");
        world.save_all();
    }
    const std::string posts_path = dir + "/data/posts.dat";
    fs::resize_file(posts_path, fs::file_size(posts_path) / 2);  // cut in half
    {
        std::fstream users(dir + "/data/users.dat", std::ios::in | std::ios::out | std::ios::binary);
        users.write("XXXX", 4);  // wrong magic text
    }
    {
        std::ofstream tags(dir + "/data/tags.txt");
        tags << "not a tag line\n";
    }
    World world(dir);
    CHECK_THROWS(world.users.load(world.files), FileError);
    CHECK_THROWS(world.posts.load(world.files), FileError);
    try {
        world.users.load(world.files);
    } catch (const FileError& error) {
        CHECK(std::string(error.what()).find("users.dat") != std::string::npos);
    }
    CHECK(!world.search.load(world.files));  // damaged, so rebuilt instead
}
