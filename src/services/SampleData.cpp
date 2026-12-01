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
#include "services/AppContext.h"
#include "services/ChatManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/PostManager.h"
#include "services/UserManager.h"

#include <cmath>
#include <string>

namespace {

constexpr int kSize = 720;

void save(Image& image, ImageStore& images, const std::string& name) {
    ExportImage(image, images.path_of(name).c_str());
    UnloadImage(image);
}

void buildings(Image& image, Color color, int ground, unsigned seed) {
    int x = 0;
    while (x < kSize) {
        seed = seed * 1103515245u + 12345u;
        const int width = 70 + static_cast<int>((seed >> 8) % 90);
        const int height = 140 + static_cast<int>((seed >> 16) % 220);
        ImageDrawRectangle(&image, x, ground - height, width - 8, height, color);
        // Lit windows.
        for (int wy = ground - height + 18; wy < ground - 20; wy += 34) {
            for (int wx = x + 12; wx < x + width - 24; wx += 26) {
                if (((wx * 7 + wy * 3) / 13 + static_cast<int>(seed)) % 3 != 0) {
                    ImageDrawRectangle(&image, wx, wy, 12, 16, Color{255, 222, 150, 220});
                }
            }
        }
        x += width;
    }
}

void campus_sunset(ImageStore& images, const std::string& name) {
    Image image = GenImageGradientLinear(kSize, kSize, 0, Color{255, 170, 95, 255}, Color{92, 60, 140, 255});
    ImageDrawCircle(&image, 470, 400, 90, Color{255, 228, 150, 255});
    buildings(image, Color{48, 36, 72, 255}, kSize - 120, 7);
    ImageDrawRectangle(&image, 0, kSize - 120, kSize, 120, Color{38, 30, 58, 255});
    save(image, images, name);
}

void library(ImageStore& images, const std::string& name) {
    Image image = GenImageGradientLinear(kSize, kSize, 0, Color{196, 226, 255, 255}, Color{120, 170, 230, 255});
    ImageDrawRectangle(&image, 110, 250, 500, 330, Color{236, 228, 214, 255});
    ImageDrawTriangle(&image, Vector2{90, 260}, Vector2{630, 260}, Vector2{360, 150}, Color{210, 196, 176, 255});
    for (int i = 0; i < 6; ++i) {
        ImageDrawRectangle(&image, 140 + i * 82, 280, 26, 280, Color{250, 246, 238, 255});
    }
    ImageDrawRectangle(&image, 320, 470, 80, 110, Color{120, 86, 60, 255});
    ImageDrawRectangle(&image, 0, 580, kSize, 140, Color{110, 176, 96, 255});
    ImageDrawRectangle(&image, 300, 580, 120, 140, Color{200, 190, 170, 255});
    save(image, images, name);
}

void cafe(ImageStore& images, const std::string& name) {
    Image image = GenImageGradientLinear(kSize, kSize, 45, Color{120, 72, 46, 255}, Color{214, 160, 104, 255});
    ImageDrawCircle(&image, 360, 420, 230, Color{236, 214, 184, 255});
    ImageDrawCircle(&image, 300, 380, 70, Color{250, 250, 250, 255});
    ImageDrawCircle(&image, 300, 380, 52, Color{150, 92, 50, 255});
    ImageDrawRectangle(&image, 365, 365, 34, 22, Color{250, 250, 250, 255});
    ImageDrawCircle(&image, 450, 470, 50, Color{246, 200, 90, 255});
    ImageDrawCircle(&image, 450, 470, 34, Color{226, 160, 60, 255});
    save(image, images, name);
}

void robot_lab(ImageStore& images, const std::string& name) {
    Image image = GenImageGradientLinear(kSize, kSize, 0, Color{40, 160, 170, 255}, Color{20, 70, 100, 255});
    ImageDrawRectangle(&image, 0, 560, kSize, 160, Color{30, 40, 52, 255});
    ImageDrawRectangle(&image, 80, 600, 560, 14, Color{240, 240, 240, 255});  // the line it follows
    ImageDrawRectangle(&image, 250, 300, 220, 200, Color{230, 236, 240, 255});
    ImageDrawRectangle(&image, 280, 220, 160, 90, Color{200, 210, 220, 255});
    ImageDrawCircle(&image, 325, 265, 18, Color{40, 200, 240, 255});
    ImageDrawCircle(&image, 395, 265, 18, Color{40, 200, 240, 255});
    ImageDrawRectangle(&image, 355, 170, 10, 50, Color{200, 210, 220, 255});
    ImageDrawCircle(&image, 360, 165, 14, Color{240, 90, 90, 255});
    ImageDrawCircle(&image, 290, 520, 38, Color{40, 44, 52, 255});
    ImageDrawCircle(&image, 430, 520, 38, Color{40, 44, 52, 255});
    save(image, images, name);
}

void sports(ImageStore& images, const std::string& name) {
    Image image = GenImageGradientLinear(kSize, kSize, 0, Color{150, 210, 255, 255}, Color{90, 170, 80, 255});
    ImageDrawRectangle(&image, 0, 380, kSize, 340, Color{76, 156, 70, 255});
    for (int i = 0; i < 6; ++i) {
        ImageDrawRectangle(&image, 0, 400 + i * 56, kSize, 26, Color{86, 170, 80, 255});
    }
    ImageDrawRectangle(&image, 120, 250, 12, 200, WHITE);
    ImageDrawRectangle(&image, 330, 250, 12, 200, WHITE);
    ImageDrawRectangle(&image, 120, 250, 222, 12, WHITE);
    ImageDrawCircle(&image, 520, 560, 46, WHITE);
    ImageDrawCircle(&image, 520, 560, 16, Color{40, 40, 40, 255});
    save(image, images, name);
}

void night_sky(ImageStore& images, const std::string& name) {
    Image image = GenImageGradientLinear(kSize, kSize, 0, Color{12, 16, 48, 255}, Color{40, 30, 90, 255});
    unsigned seed = 42;
    for (int i = 0; i < 140; ++i) {
        seed = seed * 1103515245u + 12345u;
        const int x = static_cast<int>((seed >> 4) % kSize);
        const int y = static_cast<int>((seed >> 14) % 520);
        ImageDrawCircle(&image, x, y, 1 + static_cast<int>((seed >> 24) % 3), Color{255, 255, 240, 230});
    }
    ImageDrawCircle(&image, 540, 170, 70, Color{250, 244, 210, 255});
    ImageDrawCircle(&image, 570, 150, 64, Color{18, 22, 60, 255});
    buildings(image, Color{10, 12, 28, 255}, kSize, 99);
    save(image, images, name);
}

void avatar(ImageStore& images, const std::string& name, Color a, Color b, int shape) {
    Image image = GenImageColor(256, 256, BLANK);
    ImageDrawCircle(&image, 128, 128, 127, a);
    if (shape == 0) {
        ImageDrawCircle(&image, 128, 104, 46, b);
        ImageDrawCircle(&image, 128, 236, 84, b);
    } else if (shape == 1) {
        ImageDrawTriangle(&image, Vector2{128, 40}, Vector2{40, 200}, Vector2{216, 200}, b);
    } else {
        ImageDrawCircle(&image, 128, 128, 70, b);
        ImageDrawCircle(&image, 128, 128, 34, a);
    }
    // Cut to a circle so it draws round anywhere.
    for (int y = 0; y < 256; ++y) {
        for (int x = 0; x < 256; ++x) {
            const float dx = static_cast<float>(x) - 127.5f;
            const float dy = static_cast<float>(y) - 127.5f;
            if (dx * dx + dy * dy > 127.5f * 127.5f) {
                ImageDrawPixel(&image, x, y, BLANK);
            }
        }
    }
    save(image, images, name);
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

using Painter = void (*)(ImageStore&, const std::string&);

} // namespace

void SampleData::ensure_pictures(ImageStore& images) {
    images.ensure_folders();
    if (!images.exists("app_icon.png")) {
        app_icon(images, "app_icon.png");
    }
    const struct {
        const char* name;
        Painter paint;
    } scenes[] = {
        {"art/campus_sunset.png", campus_sunset}, {"art/library.png", library},
        {"art/cafe.png", cafe},                   {"art/robot_lab.png", robot_lab},
        {"art/sports_day.png", sports},           {"art/night_sky.png", night_sky},
        {"posts/sample_1.png", campus_sunset},        {"posts/sample_2.png", sports},
        {"posts/sample_3.png", cafe},                 {"posts/sample_4.png", robot_lab},
        {"posts/sample_5.png", library},              {"posts/sample_6.png", night_sky},
    };
    for (const auto& scene : scenes) {
        if (!images.exists(scene.name)) {
            scene.paint(images, scene.name);
        }
    }
    const Color palette[][2] = {
        {{94, 129, 244, 255}, {220, 230, 255, 255}}, {{236, 112, 99, 255}, {255, 226, 220, 255}},
        {{88, 186, 140, 255}, {220, 255, 236, 255}}, {{244, 170, 66, 255}, {255, 240, 210, 255}},
        {{170, 110, 220, 255}, {240, 226, 255, 255}}, {{70, 170, 200, 255}, {214, 246, 255, 255}},
    };
    for (int i = 0; i < 6; ++i) {
        const std::string name = "avatars/avatar_" + std::to_string(i + 1) + ".png";
        if (!images.exists(name)) {
            avatar(images, name, palette[i][0], palette[i][1], i % 3);
        }
    }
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

    users.edit_profile(ayesha->id(), "Ayesha Rehman", "CS '29 | photography | robotics society", "avatars/avatar_5.png");
    users.edit_profile(hamza->id(), "Hamza Khan", "Sports week captain. Coffee first.", "avatars/avatar_6.png");
    users.edit_profile(khan->id(), "Dr. Imran Khan", "Teaching OOP and data structures.", "");
    users.edit_profile(robotics->id(), "Robotics Society", "Workshops every Friday, 5 pm, Lab 3.", "avatars/avatar_3.png");
    users.edit_profile(sara->id(), "Sara Ahmed", "Night sky and long walks.", "avatars/avatar_1.png");
    users.edit_profile(bot->id(), "FASTbot", "Your practice partner. Message me anytime!", "avatars/avatar_4.png");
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
    auto* sunset = new PhotoPost(ayesha->id(), ago(2 * Time::kHour),
                                 "Golden hour from the new block #campus #sunset", "posts/sample_1.png");
    posts.add(sunset);
    posts.add(new TextPost(hamza->id(), ago(5 * Time::kHour),
                           "Who else is pulling an all-nighter for the OOP viva? #exams #oop"));
    posts.add(new NoticePost(khan->id(), ago(Time::kDay), "OOP project viva schedule",
                             "Vivas run 4-6 December in Lab 3. Bring your laptop and be ready to explain every line."));
    posts.add(new PhotoPost(robotics->id(), ago(Time::kDay + 3 * Time::kHour),
                            "Our line-follower finally follows lines #robotics @ayesha", "posts/sample_4.png"));
    auto* poll = new PollPost(ayesha->id(), ago(3 * Time::kHour), "Best chai on campus?",
                              {"Cafe 9", "Tapal corner", "Library vending machine"});
    posts.add(poll);
    posts.add(new CarouselPost(hamza->id(), ago(2 * Time::kDay), "Sports week highlights #sportsweek #campus",
                               {"posts/sample_2.png", "posts/sample_3.png", "posts/sample_5.png"}));
    posts.add(new LostFoundPost(bilal->id(), ago(6 * Time::kHour), "Casio fx-991 calculator", "C-block, room 12", false,
                                "Has my name on the back. Please message me!"));
    posts.add(new PhotoPost(sara->id(), ago(Time::kDay + 6 * Time::kHour), "Stargazing from the hostel roof",
                            "posts/sample_6.png"));
    posts.add(new NoticePost(admin->id(), ago(3 * Time::kDay), "Library hours extended",
                             "The library stays open until 11 pm during exam weeks."));
    posts.add(new TextPost(robotics->id(), ago(2 * Time::kDay + 2 * Time::kHour),
                           "Workshop this Friday at 5 pm in Lab 3: build your first line-follower. All welcome! #robotics"));
    posts.add(new PhotoPost(bilal->id(), ago(4 * Time::kDay), "Library on a quiet morning #campus", "posts/sample_5.png"));
    posts.add(new LostFoundPost(hamza->id(), ago(Time::kDay), "Blue water bottle", "Sports complex", true,
                                "Found near the football ground."));

    // Streaks: Ayesha posted three days running.
    for (int day = 3; day >= 1; --day) {
        users.record_post(ayesha->id(), ago(day * Time::kDay));
    }
    users.record_post(ayesha->id(), ago(2 * Time::kHour));

    // ----- Interaction: likes, votes and nested comments -----
    posts.toggle_like(sunset->id(), hamza->id());
    posts.toggle_like(sunset->id(), bilal->id());
    posts.toggle_like(sunset->id(), sara->id());
    posts.vote(poll->id(), hamza->id(), 0);
    posts.vote(poll->id(), bilal->id(), 0);
    posts.vote(poll->id(), khan->id(), 1);
    Comment* wow = posts.add_comment(sunset->id(), hamza->id(), "This is unreal! #campus");
    Comment* thanks = posts.add_comment(sunset->id(), ayesha->id(), "Thanks! Taken right after the quiz", wow->id());
    posts.add_comment(sunset->id(), hamza->id(), "Worth it @ayesha", thanks->id());
    posts.add_comment(sunset->id(), bilal->id(), "Which camera was this?");
    posts.toggle_comment_like(sunset->id(), wow->id(), ayesha->id());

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
