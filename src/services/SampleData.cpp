#include "services/SampleData.h"

#include "raylib.h"

#include "models/AdminAccount.h"
#include "models/BotAccount.h"
#include "models/CarouselPost.h"
#include "models/Chat.h"
#include "models/Comment.h"
#include "models/FacultyAccount.h"
#include "models/Group.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/SocietyAccount.h"
#include "models/StudentAccount.h"
#include "models/TextPost.h"
#include "models/VideoPost.h"
#include "services/AppContext.h"
#include "services/ChatManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

#include <string>

namespace {

void save(Image& image, ImageStore& images, const std::string& name) {
    ExportImage(image, images.path_of(name).c_str());
    UnloadImage(image);
}

// The app mark (section 8): a camera-lens ring around the letter F, 256 x 256.
void app_icon(ImageStore& images, const std::string& name) {
    const Color blue{25, 92, 196, 255};
    Image image = GenImageColor(256, 256, BLANK);
    ImageDrawCircle(&image, 128, 128, 126, blue);
    ImageDrawCircle(&image, 128, 128, 98, WHITE);
    ImageDrawCircle(&image, 206, 50, 16, blue);
    ImageDrawRectangle(&image, 92, 68, 26, 122, blue);   // the F
    ImageDrawRectangle(&image, 92, 68, 78, 24, blue);
    ImageDrawRectangle(&image, 92, 118, 62, 22, blue);
    save(image, images, name);
}

} // namespace

void SampleData::ensure_pictures(ImageStore& images) {
    images.ensure_folders();
    if (!images.exists("app_icon.png")) {
        app_icon(images, "app_icon.png");
    }
    // The sample photos, videos and avatars are real files shipped in
    // resources/images; nothing else is drawn. A picture that is missing is
    // shown as a plain black square (Paint::placeholder).
}

bool SampleData::seed_if_empty(AppContext& ctx) {
    UserManager& users = ctx.users;
    PostManager& posts = ctx.posts;
    if (!users.all().empty()) {
        return false;
    }
    const Time now = Time::now();
    const auto ago = [&now](Time::seconds_type seconds) { return Time(now.seconds() - seconds); };

    // ----- Accounts of every type -----
    Account* bot = users.add(new BotAccount("fastbot", "FASTbot", "fastbot-practice"));
    Account* admin = users.add(new AdminAccount("admin", "Campus Admin", kPassword));
    Account* khan = users.sign_up_faculty("drkhan", "Dr. Imran Khan", kPassword, "Computer Science");
    Account* robotics = users.sign_up_society("robotics", "Robotics Society", kPassword,
                                              "We build robots, run workshops and compete nationally.");
    Account* ayesha = users.sign_up_student("ayesha", "Ayesha Rehman", kPassword, "i26-1234");
    Account* hamza = users.sign_up_student("hamza.k", "Hamza Khan", kPassword, "i25-0456");
    Account* sara = users.sign_up_student("sara", "Sara Ahmed", kPassword, "l24-7788");
    Account* bilal = users.sign_up_student("bilal", "Bilal Tariq", kPassword, "i24-1001");

    // Profile pictures from resources/images/avatars, reused round the accounts.
    users.edit_profile(ayesha->id(), "Ayesha Rehman", "CS '29 | photography | robotics society", "avatars/avatar_3.png");
    users.edit_profile(hamza->id(), "Hamza Khan", "Sports week captain. Coffee first.", "avatars/avatar_2.png");
    users.edit_profile(khan->id(), "Dr. Imran Khan", "Teaching OOP and data structures.", "avatars/avatar_5.png");
    users.edit_profile(robotics->id(), "Robotics Society", "Workshops every Friday, 5 pm, Lab 3.", "avatars/avatar_1.png");
    users.edit_profile(sara->id(), "Sara Ahmed", "Night sky and long walks.", "avatars/avatar_6.png");
    users.edit_profile(bilal->id(), "Bilal Tariq", "Professional lift user. Amateur everything else.", "avatars/avatar_4.png");
    users.edit_profile(bot->id(), "FASTbot", "Your practice partner. Message me anytime!", "avatars/avatar_7.png");
    users.edit_profile(admin->id(), "Campus Admin", "Keeping FASTagram friendly.", "avatars/avatar_2.png");
    users.set_private(sara->id(), true);

    // ----- The follow graph -----
    users.follow(ayesha->id(), hamza->id());
    users.follow(hamza->id(), ayesha->id());
    users.follow(ayesha->id(), khan->id());
    users.follow(ayesha->id(), robotics->id());
    users.follow(hamza->id(), robotics->id());
    users.follow(bilal->id(), ayesha->id());
    users.follow(bilal->id(), hamza->id());
    users.follow(sara->id(), ayesha->id());
    users.follow(ayesha->id(), bot->id());     // the bot follows back
    users.follow(ayesha->id(), sara->id());    // sara is private: a pending request
    users.follow(hamza->id(), bilal->id());

    // ----- Posts of every kind, with past times -----
    // The photos and videos are the files in resources/images/posts.
    auto* cafe = new PhotoPost(ayesha->id(), ago(2 * Time::kHour),
                               "Came for one chai. Stayed three hours and settled tabs vs spaces (tabs lost). #cafe #campus",
                               "posts/sample_cafe.jpg");
    posts.add(cafe);
    posts.add(new VideoPost(ayesha->id(), ago(Time::kHour),
                            "POV: the TA says \"quick question about your code\" #oop", "posts/sample_v_selfie.mp4",
                            "posts/sample_v_selfie.jpg", 2933));
    posts.add(new TextPost(hamza->id(), ago(5 * Time::kHour),
                           "Who else is pulling an all-nighter for the OOP viva? #exams #oop"));
    posts.add(new NoticePost(khan->id(), ago(Time::kDay), "OOP project viva schedule",
                             "Vivas run 4-6 December in Lab 3. Bring your laptop and be ready to explain every line."));
    posts.add(new VideoPost(robotics->id(), ago(5 * Time::kHour),
                            "Live from Lab 3: hardware debugging, which is software debugging that fights back. #robotics",
                            "posts/sample_v_lab.mp4", "posts/sample_v_lab.jpg", 23233));
    posts.add(new PhotoPost(robotics->id(), ago(Time::kDay + 3 * Time::kHour),
                            "When the line-follower follows everything except the line. Debugging continues #robotics @ayesha",
                            "posts/sample_robot.jpg"));
    auto* poll = new PollPost(ayesha->id(), ago(3 * Time::kHour), "Best chai on campus?",
                              {"Cafe 9", "Tapal corner", "Library vending machine"});
    posts.add(poll);
    posts.add(new PhotoPost(ayesha->id(), ago(7 * Time::kHour),
                            "Started the 11:59 assignment at 11:30. Character development is scheduled for next semester. "
                            "#deadlines",
                            "posts/sample_deadline.jpg"));
    posts.add(new PhotoPost(hamza->id(), ago(9 * Time::kHour),
                            "The lab dress code said smart casual. He heard Wild West. #labday", "posts/sample_cowboy.jpg"));
    posts.add(new VideoPost(hamza->id(), ago(12 * Time::kHour),
                            "Reunited after one entire weekend apart. Emotional damage. #squad", "posts/sample_v_hug.mp4",
                            "posts/sample_v_hug.jpg", 1994));
    posts.add(new CarouselPost(hamza->id(), ago(2 * Time::kDay),
                               "Week in review: lanyards, food stalls and one very short lift ride #weekinreview #campus",
                               {"posts/sample_squad.jpg", "posts/sample_lanyards.jpg", "posts/sample_lift.jpg"}));
    posts.add(new PhotoPost(hamza->id(), ago(3 * Time::kDay),
                            "Thinking about the viva like it's a business merger #oop", "posts/sample_cap.jpg"));
    posts.add(new LostFoundPost(bilal->id(), ago(6 * Time::kHour), "Casio fx-991 calculator", "C-block, room 12", false,
                                "Has my name on the back. Please message me!"));
    posts.add(new PhotoPost(bilal->id(), ago(20 * Time::kHour),
                            "Kurta ironed, flowers ready, viva in 12 hours. Priorities sorted. #campus",
                            "posts/sample_bouquet.jpg"));
    posts.add(new VideoPost(bilal->id(), ago(Time::kDay),
                            "Accidentally wore matching kurtas. Legally we are a band now. #twinning",
                            "posts/sample_v_twins.mp4", "posts/sample_v_twins.jpg", 1965));
    posts.add(new PhotoPost(bilal->id(), ago(4 * Time::kDay),
                            "Took the lift up one floor. We are not proud. We are not sorry either. #campus",
                            "posts/sample_lift.jpg"));
    posts.add(new PhotoPost(sara->id(), ago(Time::kDay + 6 * Time::kHour),
                            "Main character energy, campus edition #goldenhour", "posts/sample_balcony.jpg"));
    posts.add(new PhotoPost(khan->id(), ago(2 * Time::kDay),
                            "Medal on the lanyard, grass on the suit. Congratulations to our winners, you earned the "
                            "photo op. #achievement",
                            "posts/sample_medal.jpg"));
    posts.add(new PhotoPost(robotics->id(), ago(6 * Time::kDay),
                            "Happy birthday to our resident rocket man! Ignition at 9, cake at 10, launch delayed due to "
                            "cake. #birthday",
                            "posts/sample_birthday.jpg"));
    posts.add(new NoticePost(admin->id(), ago(3 * Time::kDay), "Library hours extended",
                             "The library stays open until 11 pm during exam weeks."));
    posts.add(new TextPost(robotics->id(), ago(2 * Time::kDay + 2 * Time::kHour),
                           "Workshop this Friday at 5 pm in Lab 3: build your first line-follower. All welcome! #robotics"));
    posts.add(new LostFoundPost(hamza->id(), ago(Time::kDay), "Blue water bottle", "Sports complex", true,
                                "Found near the football ground."));

    // Streaks: Ayesha posted three days running.
    for (int day = 3; day >= 1; --day) {
        users.record_post(ayesha->id(), ago(day * Time::kDay));
    }
    users.record_post(ayesha->id(), ago(2 * Time::kHour));

    // ----- Interaction: likes, votes and nested comments -----
    posts.toggle_like(cafe->id(), hamza->id());
    posts.toggle_like(cafe->id(), bilal->id());
    posts.toggle_like(cafe->id(), sara->id());
    posts.vote(poll->id(), hamza->id(), 0);
    posts.vote(poll->id(), bilal->id(), 0);
    posts.vote(poll->id(), khan->id(), 1);
    Comment* three = posts.add_comment(cafe->id(), hamza->id(), "Three hours?? You still owe me viva prep #campus");
    Comment* prep = posts.add_comment(cafe->id(), ayesha->id(), "The chai WAS the viva prep", three->id());
    posts.add_comment(cafe->id(), hamza->id(), "Respect @ayesha", prep->id());
    posts.add_comment(cafe->id(), bilal->id(), "Tabs lost? Justice finally");
    posts.toggle_comment_like(cafe->id(), three->id(), ayesha->id());

    // ----- Chats -----
    Chat* chat = ctx.chats.open_with(ayesha->id(), hamza->id());
    ctx.chats.send_text(chat->id(), hamza->id(), "Are you done with the PostManager?");
    ctx.chats.send_text(chat->id(), ayesha->id(), "Almost, only the undo is left");
    ctx.chats.send_text(chat->id(), hamza->id(), "Nice. Viva prep in the group at 2?");
    ctx.chats.mark_seen(chat->id(), ayesha->id());
    Chat* bot_chat = ctx.chats.open_with(ayesha->id(), bot->id());
    ctx.chats.send_text(bot_chat->id(), bot->id(),
                        "Hey! I'm FASTbot, your practice partner. Send me anything and I'll reply.");

    // ----- Society members and a study group -----
    if (Group* club = ctx.groups.society_group(robotics->id())) {
        ctx.groups.join(club->id(), ayesha->id());
        ctx.groups.join(club->id(), hamza->id());
        ctx.groups.join(club->id(), bilal->id());
        ctx.groups.set_role(club->id(), robotics->id(), ayesha->id(), GroupRole::Kind::Moderator);
    }
    Group* study = ctx.groups.create_study_group(ayesha->id(), "OOP viva prep", "Revising the course before the viva.");
    ctx.groups.add_member(study->id(), ayesha->id(), "hamza.k");
    ctx.groups.add_member(study->id(), ayesha->id(), "bilal");
    ctx.groups.set_role(study->id(), ayesha->id(), hamza->id(), GroupRole::Kind::Moderator);
    posts.add(new TextPost(hamza->id(), ago(Time::kHour), "Let's revise the rule of five tomorrow at 2.", study->id()));
    return true;
}
