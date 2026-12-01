# FASTagram codebase guide

This guide explains how FASTagram is built, where every feature of the project
handbook lives, and why the code is shaped the way it is. Read it before the
viva: every examiner question about "where" or "why" should be answerable from
here, and the file names below take you straight to the code.

- **Size:** about 17,500 lines of C++17 in 145 headers and 135 source files, plus about 1,300 lines of tests.
- **Scope:** all 54 Core features of the handbook. None of the optional (Advanced) features are included; see [What is not included](#9-what-is-not-included).
- **Status:** builds with MinGW and with Visual Studio (MSVC) with no warnings in our code; 49 automated tests (346 checks) pass on both.

---

## Contents

1. [Building and running](#1-building-and-running)
2. [The five layers](#2-the-five-layers)
3. [How one frame works](#3-how-one-frame-works)
4. [Following a few actions through the code](#4-following-a-few-actions-through-the-code)
5. [Every class, folder by folder](#5-every-class-folder-by-folder)
6. [Data files](#6-data-files)
7. [Feature map: handbook Id to code](#7-feature-map-handbook-id-to-code)
8. [Integration rules (section 7) and course techniques (6.14)](#8-integration-rules-section-7-and-course-techniques-614)
9. [What is not included](#9-what-is-not-included)
10. [Testing](#10-testing)
11. [Viva preparation and a suggested split](#11-viva-preparation-and-a-suggested-split)

---

## 1. Building and running

| Toolchain | Steps |
|---|---|
| Visual Studio 2022 | Run `build-VisualStudio2022.bat`, open the generated `.sln`, build, run `OOP_Project`. |
| Visual Studio 2026 | Run `build-VisualStudio2026.bat`, open `OOP_Project.slnx`, build. |
| MinGW-w64 | Run `build-MinGW-W64.bat`, then `mingw32-make config=debug_x64`. |

- The first premake run downloads raylib into `build/external`. **Re-run premake after adding a `.cpp` file**, because the generated project only lists the files that existed when it was generated.
- The program finds the project folder by itself (`Application::find_project_root`), so it can be started from the project root or from `bin/Debug`.
- On the first run it draws the sample pictures and creates a sample campus. Every sample account (`ayesha`, `hamza.k`, `sara`, `bilal`, `drkhan`, `robotics`, `admin`) uses the password **`password123`**.
- Delete the `data/` folder to start again from the sample campus.

**Command-line options** (in [main.cpp](src/app/main.cpp)):

| Option | Effect |
|---|---|
| `--data <folder>` | Use another data folder (handy for a clean demo). |
| `--screenshots <folder>` | Walk through every screen, save a PNG of each, then exit. Used to check the UI. |

**Tests:** build and run `FASTagramTests` (a second project in the same solution).

**Keyboard:** Esc goes back, Ctrl+N opens a new post, F11 toggles full screen, and F1 toggles the layout overlay.

---

## 2. The five layers

```
app       Application, main.cpp            creates everything, runs the loop
ui        widgets, views, actions, screens what you see and click (raylib)
services  managers                         rules that involve many objects, files
models    Account, Post, Comment, ...      the data classes; no raylib, no ui
core      Time, BinaryIO, Session, Theme…  small value classes and helpers
```

**The rule (section 4):** a layer includes only the layers below it. This was checked with `grep` during review:
- `core` includes nothing above it;
- `models` never includes `raylib.h`, `services`, `ui` or `app`;
- `services` never includes `ui` or `app`;
- `ui` never includes `app`.

The rule has three useful consequences:

- **Managers can be tested without a window.** The whole `tests/` folder runs as a console program.
- **Models cannot draw.** Drawing lives in matching *view classes*: `PhotoPost` is drawn by `PhotoPostCard`. This is the "stronger design" of section 4; README.txt states that we chose it.
- **Modules do not include each other.** Interaction and notifications need each other. Instead of including each other, managers *announce events* on an `EventBus` and others *listen* (see section 4 below).

---

## 3. How one frame works

`Application::frame()` ([Application.cpp](src/app/Application.cpp)) runs about 60 times a second:

1. `posts_.update(dt)` counts down pending deletes. When five seconds pass, the delete becomes final.
2. `chats_.update(dt)` moves messages to *Delivered* and lets the practice-partner bot read and reply.
3. `screens_->update(dt)` ([ScreenManager.cpp](src/ui/screens/ScreenManager.cpp)) does the following, in order:
   - `Input::begin_frame()` reads the mouse once for the whole frame;
   - keyboard shortcuts run their `Action` objects;
   - the `Modal` updates first; while it is open, everything else is *blocked*;
   - the `Toast`, the top bar (back arrow) and the bottom bar update, consuming their clicks;
   - the visible `Screen` updates inside a clip rectangle, so it cannot react outside its area;
   - **pending navigation is applied last** (see below).
4. `screens_->draw()` draws the screen, the bars, then the toast, dialog, tooltip and overlay.
5. Every 0.5 s, `save_changed()` saves each manager whose `is_changed()` is true.

**Why navigation is deferred.** If a button inside a screen popped that same screen immediately, the screen would be deleted while its own `update()` is still running, which is undefined behaviour. So `push()`, `back()` and `go_tab()` only *queue* the change, and `apply_pending()` performs it after the update. The newly visible screen then gets `on_show()` and one `update(0)` with input blocked, so it is laid out before it is first drawn.

**Clicks are consumed.** `Input::clicked(rect)` returns true for only the first control that asks for that click. Controls are updated top-down (dialog, toast, bars, screen), so a click on the bottom bar never also reaches the post under it.

---

## 4. Following a few actions through the code

### Liking a post (I1, N1, N3, section 7)

1. `PostCard::update` sees the heart clicked and calls `like()`, which calls `ctx_.posts.toggle_like(post_id, me)`.
2. `PostManager::toggle_like` checks the visibility rule, then calls `Post::toggle_like`, which is inherited from **`Likeable`**. The list of likers and the count are the same vector, so they can never disagree.
3. The manager calls `mark_changed()`, so the post will be saved.
4. The manager publishes `AppEvent(PostLiked)` on the `EventBus`. Each listener then reacts in its own class:
   - `NotificationManager::on_event` creates a `LikeNotification` and adds one to the unread count. The bell badge reads that count.
   - `ActivityLogger::on_event` appends a line to `activity.log`.

The like code never mentions notifications or the log. That is the listener arrangement section 7 asks for.

### Deleting a post with Undo (P5, I7, section 7)

1. The card's menu asks the account `me->can_delete_post(author)`. That is a **virtual** call: the base `Account` allows the author only, and `AdminAccount` overrides it to allow anyone.
2. `PostManager::delete_post` removes the post from the list and wraps it in a **`DeletePostAction`** (an `UndoableAction`). While pending, the action *owns* the post.
3. The toast's *Undo* calls `undo_delete()`, which returns the post to the list.
4. After five seconds, `update()` calls `commit()`, which calls `PostManager::destroy`:
   - it publishes `PostDeleted`, so notifications about the post and its tag lines are removed;
   - it `delete`s the post, and **the `Post` destructor deletes its comments** (composition);
   - it deletes the picture file if no other post uses it.

### Following a private account (A5, R6, R2)

1. `UserManager::follow` sees the target is private. Instead of following, it creates a **`FollowRequest`** in the *Pending* state and publishes `FollowRequested`, which produces a notification.
2. The private account accepts from the requests screen. `FollowRequest::accept()` only works from *Pending*; anything else throws. Then **`Account::follow(follower, target)`**, a static method, updates *both* accounts' lists in one call, and `FollowAccepted` notifies the requester.
3. Every screen then asks the one visibility rule, `Account::content_visible_to(viewer)`, so the feed, explore, search and profile all start showing the posts together.

### Saving and loading (D1)

- **Save:** for each record, `BinaryIO::write_record` writes the **type tag**, the **record size**, and the bytes the object writes about itself (`Serializable::write`). The file starts with `FTG1`, the version and the record count. `FileManager::save_binary` writes to `name.tmp` and renames it over the old file.
- **Load:** read the header, then for each record `read_record` gives the tag and the bytes. A **factory** (`PostFactory::create(tag)`) makes the right derived class, and the object reads itself (`read_into`). If the bytes are not used up exactly, the file is damaged. Records refer to each other by Id, never by pointer.

---

## 5. Every class, folder by folder

### core — value classes and helpers ([src/core](src/core))

| Class | Responsibility | Course technique |
|---|---|---|
| `Time` | Seconds since 1970; `label()` gives "5 min ago", "Yesterday", "12 Mar"; `day_number()` for streaks | value class, friend operators `- + < > <= >= == !=`, `<<` (P7) |
| `RollNumber` | Validates `i26-1234` (campus letter, year, dash, serial) | value class that validates itself (X1) |
| `Session` | Who is signed in; up to 3 open accounts; `switch_to()` | no global variable (A2, A7) |
| `Theme` | All colours; one static instance; `toggle()` | static members (T1) |
| `TextParser` | Splits text into plain runs, #hashtags and @mentions | the one parser (P6, Q2) |
| `BinaryIO` | Fixed-size numbers, strings (length + characters), the file header, records (tag + size + bytes) | section 5 rules |
| `Serializable` | Abstract `write()`/`read()` every saved model implements | abstract interface (D1) |
| `Config` | `config.txt` key=value settings; `operator<<` and `operator>>` | non-member stream operators (D2) |
| `Picture` | Raw RGBA pixels: crop, resize, circle mask | **rule of five**: deep copy, move, destructor (C3) |
| `AppEvent`, `EventListener`, `EventBus` | Events carry Ids; listeners subscribe; the bus delivers | listener pattern (N3, section 7) |
| `AppError` → `ValidationError`, `PermissionError`, `FileError` | Expected errors, caught in one place and shown to the user | exception hierarchy (D3) |

### models — the data ([src/models](src/models))

**Accounts (A1–A7, X1, X5, M6)**
- `Account` (abstract) keeps private data. Its constructor checks every sign-up rule before taking an Id, and its setters validate. Static `follow`/`unfollow`/`block` keep both accounts consistent. `content_visible_to()` and `is_hidden_from()` are **the one visibility rule**. It also holds the streak. Its virtual permissions are `can_post_notice()`, `can_delete_post()`, `can_delete_comment()`, `badge()`, `subtitle()` and `is_bot()`.
- `StudentAccount` (has a `RollNumber`), `FacultyAccount`, `SocietyAccount`, `AdminAccount` and `BotAccount` (with `reply_to()`) each chain their constructor to `Account(...)` and override what differs.
- `AccountFactory::create(tag)` turns a saved tag into the right class.
- `FollowRequest` moves Pending → Accepted or Pending → Declined only (R6).

**Posts (P1–P7, X2, X4)**
- `Post` (abstract) derives from `Likeable` and `Serializable`. It **owns its comments** (copying is deleted). `operator<` orders by time. `validate_caption()` is virtual, so each kind can tighten it.
- `PhotoPost`, `TextPost` (1–280 characters), `CarouselPost` (1–5 pictures, `operator[]` with a range check), `PollPost` (2–4 options, one vote per user), `NoticePost` (pinned) and `LostFoundPost` (Open → Claimed by the poster only).
- `PostDraft` is what the new-post form collects; `PostFactory` is **the one place** that decides the class. It also asks the account whether it may post a notice.
- `Comment` derives from `Likeable` and **owns its replies**, so the same code handles every nesting level (I2, I3).
- `Likeable` is the like list shared by posts and comments.
- `Profile` is an account plus its posts, by reference (composition). Its counts are const functions, and `operator<<` writes the export (R1, D5).

**Messages (M1–M3)**
- `Message` (abstract), `TextMessage`, `PhotoMessage` and `MessageFactory`.
- `MessageStatus`: Sent → Delivered → Seen, forward only; `label()` decides what is shown (M3).
- `Chat` owns its messages and computes `summary_for()` and `unread_for()` (M1).

**Notifications (N1)**
- `Notification` (abstract) has virtual `describe()` (its own sentence) and `target()` (where a click goes).
- `PostNotification` stores a post Id; `LikeNotification`, `CommentNotification` and `NoticeNotification` derive from it.
- `FollowNotification`, `FollowRequestNotification` and `FollowAcceptedNotification`, plus `NotificationFactory` and `NotificationTarget`.

**Groups (X5, X6)**
- `Group` holds member Ids with a `GroupRole` (aggregation, no copies). A society group is open; a study group is private.
- `GroupRole` (None/Member/Moderator/Owner) answers `can_post()`, `can_delete_any_post()`, `can_add_members()` and `can_change_roles()`: **permissions travel with the role**.

**Badges (X8)**
- `Badge` (abstract) has `is_earned(const Profile&)`.
- `FirstPostBadge`, `StreakBadge(days)`, `PopularBadge(followers)` and `WellLikedBadge(likes)` **each decide for themselves**, with no ladder of if statements.

**Filters (C4)**
- `Filter` (abstract) is a **functor**: `void operator()(Picture&) const`. `set_strength()` returns `*this`.
- `GrayscaleFilter`, `BrightnessFilter`, `ContrastFilter` and `BlurFilter`.
- `FilterChain` owns its filters (**rule of three** through `clone()`) and chains: `chain.grayscale(1).brightness(0.2)`. `apply()` works on a deep copy.

### services — managers and rules across objects ([src/services](src/services))

| Class | Responsibility | Files |
|---|---|---|
| `UserManager` | Accounts, sign up and log in, the follow graph and requests, block/mute/restrict, delete account (publishes `AccountDeleted` first) | users.dat, follows.dat, users_index.txt |
| `PostManager` | Posts and comments, feeds, edit/delete/undo, likes, comments, votes, claims, the restrict rule for comments | posts.dat, comments.dat |
| `DeletePostAction` / `UndoableAction` | The action object with a take-back (I7) | |
| `FeedOrder` → `NewestFirstOrder`, `MostLikedOrder`, `FollowingOnlyOrder` | Feed orders as **functors** (`operator()`), swappable (F4) | |
| `ChatManager` | Chats, sending, delivery states, bot replies (M1–M3, M6) | messages.dat |
| `NotificationManager` | Listens to events, creates notifications, keeps the unread count together with the list (N1, N2) | notifications.dat |
| `ActivityLogger` | Listens to events, writes activity.log (N3) | activity.log |
| `SearchEngine`, `SearchQuery`, `SearchResult` | People, posts and tag search; the tag index; ranking with `operator<` (Q1, Q2) | tags.txt |
| `GroupManager` | Society groups (created on `AccountCreated`) and study groups (X5, X6) | groups.dat |
| `BadgeCatalog` | Owns the badges and asks each one | |
| `ImageStore` | Every texture and picture file; save, list, delete only its own files (C2) | resources/images |
| `FileManager` | The data folder; atomic binary save; every text format; quarantine of damaged files (D1–D3, D5) | |
| `SampleData` | Draws the sample pictures in code and fills an empty campus | |
| `AppContext` | A bundle of references to the services, handed to every screen | |

### ui — what you see ([src/ui](src/ui))

- **Frame helpers:** `Input` (the one mouse; click consuming, clip, block, cursor, tooltip), `Layout` (480 px centred column, bars, F1 overlay), `Typography` (fonts, wrapping), `Icons` (every icon drawn in code), and `Paint` (panels, pills, pictures).
- **Widgets:** every control derives from **`Widget`**. Its `update()` does hover, the hand or text cursor and the tooltip once for all controls (T2).
  - `Button`, and `IconButton` and `Chip` (both derive from Button);
  - `TextBox` (one focused box at a time, held in a static member), `Toggle`, `Slider`, `ScrollView`, `Avatar`;
  - `LinkText`: clickable #tags and @names, built on `TextParser`;
  - `Modal` (confirm, prompt, alert, choices) and `Toast` (T4).
- **Views:**
  - **`PostCard`** draws the parts every post shares; `PhotoPostCard`, `TextPostCard`, `CarouselPostCard`, `PollPostCard`, `NoticePostCard` and `LostFoundPostCard` draw the body and the grid tile.
  - `PostCardFactory` picks the card class. `PostList` (a feed) and `PostGrid` (3 columns) draw cards **through the base class**: one loop for every kind, and the same draw is used by the feed and the grid (F1, F2).
  - **`MessageBubble`** → `TextBubble`, `PhotoBubble`, plus `BubbleFactory` (M2).
- **Actions:** `Action` → `BackAction`, `NewPostAction`, `FullscreenAction` and `OverlayAction`. Shortcuts and on-screen controls run the **same objects** (T3).
- **Screens:** `Screen` (abstract, virtual destructor) and **`ScreenManager`**, which owns the five tab screens and the stack (F3), plus:

| Screen | Handbook screen | Features |
|---|---|---|
| `LoginScreen` | 01 | A2, A7 (adding an account) |
| `SignUpScreen` | 01 (Create an account) | A1, A3, X1 |
| `HomeScreen` | 02 | F1, F4, X2 (pinned notice) |
| `ExploreScreen` | 03 | F2, Q1, Q2 |
| `NewPostScreen` | 04 | C1–C4, P1–P4, X2, X4 |
| `PostDetailScreen` | 05 | I1–I3, P5, P6 |
| `ProfileScreen` | 06 | R1, R2, R4, A5, X8, D5 |
| `ChatListScreen`, `ChatScreen` | 08 | M1–M3, M6 |
| `NotificationScreen` | 09 | N1, N2 |
| `CampusBoardScreen` | 10 | X2, X4 |
| `SettingsScreen` | 11 | T1–T3, A5, A7 |
| `SocietyScreen` | 12 | X5 |
| `PeopleListScreen` | followers, following, members | R3 (one class, several lists), X5, X6 |
| `EditProfileScreen` | Edit form | A4, A5, A6 |
| `AccountSwitcherScreen`, `FollowRequestsScreen`, `GroupsScreen`, `GroupScreen`, `TagScreen` | | A7, R6, X6, Q2 |

### app ([src/app](src/app))

**`Application`** owns everything. Its members are declared in dependency order, so they are built in that order and destroyed in reverse. `ScreenManager` is a `unique_ptr` so that it is destroyed *before* the window closes, because screens release GPU textures.

`Application` subscribes the listeners (posts, chats, groups, search, notifications, then the log), loads the data (reporting damage in one dialog), seeds the sample campus, runs the loop and saves on exit.

---

## 6. Data files

All files live in `data/`.

**Binary files** (`.dat`) are written through `FileManager::save_binary` (temp file + rename):

```
header:  'F' 'T' 'G' '1' | version (u32) | record count (u32)
record:  type tag (u8)   | record size (u32) | the object's own bytes
         numbers fixed size, strings = length (u32) + characters,
         lists = count (u32) + each element, links between records = Ids
```

| File | Contents |
|---|---|
| users.dat | every account; tag = `AccountType` (1 Student … 5 Bot) |
| follows.dat | follow pairs (header count), then follow requests as records, then blocks, mutes and restricts |
| posts.dat | every post; tag = `PostType` (1 Photo … 6 LostFound) |
| comments.dat | per post: post Id, count, comment records (each with its nested replies) |
| messages.dat | chat records, each holding its message records (tag = `MessageType`) |
| notifications.dat | tag = `NotificationKind` |
| groups.dat | society member lists and study groups, tag = `GroupKind` |

**Text files:**

| File | Contents |
|---|---|
| config.txt | `theme`, `window_width`, `window_height`, `usage_limit_minutes`, `next_id.<kind>`; read first |
| users_index.txt | `username roll_number id` per line |
| tags.txt | `#tag id id id`; rebuilt from the posts if missing or damaged |
| activity.log | one appended line per important action |
| export_<username>.txt | the profile summary (Profile → Export summary) |

**Damage (D3):** any failed read throws. `Application::load_part` catches it as a `FileError`, renames the files to `*.damaged` so saving cannot overwrite them, continues with empty data, and shows every problem in one dialog at startup.

**Ids (D1):** each class has a static `next_id_`. After loading, it becomes the larger of "highest loaded Id + 1" and `config.txt`'s `next_id.<kind>`.

---

## 7. Feature map: handbook Id to code

| Id | Feature | Main code | Tested in |
|---|---|---|---|
| A1 | Sign up | `Account` constructor and validators; `UserManager::sign_up_*`; `SignUpScreen` | ModelTests, ServiceTests |
| A2 | Log in / out | `Account::check_password` (FNV-1a hash with username salt); `Session`; `LoginScreen`; `ScreenManager::log_out` | CoreTests, ServiceTests |
| A3 | Account types | `StudentAccount`, `FacultyAccount`, `SocietyAccount`, `AdminAccount` | ModelTests |
| A4 | Edit profile | validated setters; `UserManager::edit_profile`; `EditProfileScreen` | ModelTests |
| A5 | Private account | `Account::content_visible_to`; `UserManager::set_private` | Model + Integration |
| A6 | Delete account | `UserManager::delete_account` → `AccountDeleted` → every manager purges | IntegrationTests |
| A7 | Switch account | `Session::switch_to`; `AccountSwitcherScreen`; `LoginScreen(adding)` | CoreTests |
| P1–P4 | Post kinds | `PhotoPost`, `TextPost`, `CarouselPost::operator[]`, `PollPost::vote` | ModelTests |
| P5 | Edit and delete | `Account::can_delete_post` (virtual); `PostManager::edit_caption/delete_post` | ServiceTests |
| P6 | Hashtags and mentions | `TextParser`; `LinkText`; links open `TagScreen` / profile | CoreTests |
| P7 | Time labels | `Time::label` + operators | CoreTests |
| F1 | Home feed | `PostManager::home_feed`; `PostList` draws through `PostCard*` | ServiceTests |
| F2 | Explore grid | `PostManager::explore`; `PostGrid` uses `draw_tile` | ServiceTests |
| F3 | Screens and back | `Screen`, `ScreenManager` (stack, deferred changes, Esc) | screenshot run |
| F4 | Sorting | `FeedOrder` functors | ServiceTests |
| C1 | New post | `NewPostScreen` → `PostDraft` → `PostFactory` | ModelTests |
| C2 | Pick a picture | drag-and-drop or the `resources/images/art` folder; `ImageStore::save_picture` copies into `posts/` | ServiceTests |
| C3 | Crop and preview | `Picture` deep copies; `cropped_square`; Cancel drops the copy | CoreTests |
| C4 | Filters | `Filter` functors; `FilterChain` chaining | ModelTests |
| I1 | Like | `Likeable`; heart pop; double-click on pictures | ModelTests |
| I2 | Comments and replies | `Comment` owns replies; `PostDetailScreen` (collapse, delete) | Model + Service |
| I3 | Comment likes | `Comment : Likeable` | ModelTests |
| I7 | Undo delete | `DeletePostAction`; toast with Undo | IntegrationTests |
| R1 | Profile | `Profile`; `ProfileScreen` (counts, grid, badges) | ModelTests |
| R2 | Follow | `Account::follow` (both sides) | ModelTests |
| R3 | People lists | `PeopleListScreen` (one class, three modes, search box) | screenshot run |
| R4 | Block, mute, restrict | `Account::block`; `has_muted` in the feed; `PostManager::comment_visible` | Integration |
| R6 | Follow requests | `FollowRequest` states; `FollowRequestsScreen` | Model + Integration |
| Q1 | Find people | `SearchEngine::find_people`, `SearchQuery::score`, `SearchResult::operator<`, `RollNumber==` | ServiceTests |
| Q2 | Find posts and tags | `SearchEngine::find_posts/posts_with_tag`; tags.txt | ServiceTests |
| M1 | Chat list | `Chat::summary_for/unread_for`; `ChatListScreen` | ModelTests |
| M2 | Chat screen | `MessageBubble` family; `ChatScreen` | screenshot run |
| M3 | Delivery status | `MessageStatus`; label under my last message | ModelTests |
| M6 | Practice partner | `BotAccount::reply_to`; `ChatManager::update`; the bot follows back | ServiceTests |
| N1 | Notifications | `Notification` family; `NotificationManager::on_event`; `NotificationScreen` | ServiceTests |
| N2 | Read state | `mark_read`, `mark_all_read`, `clear` keep the count with the list | ServiceTests |
| N3 | Activity log | `ActivityLogger` listens | IntegrationTests |
| T1 | Theme | `Theme` static instance; Settings toggle; saved in config.txt | screenshot run |
| T2 | Window behaviour | `Layout` column; `Widget::update` (hover, cursor, tooltip); min 360×640 | screenshot run |
| T3 | Shortcuts | `Action` objects bound in `ScreenManager` and used by Settings and the tab bar | |
| T4 | Toasts and dialogs | `Toast`, `Modal` | |
| D1 | Binary files | `Serializable`, `BinaryIO` records, factories, `FileManager` | Service + Core |
| D2 | Text files | `Config` operators; `FileManager` text formats | CoreTests |
| D3 | Startup check | `FileError`; `Application::load_part`; one dialog | ServiceTests + manual run |
| D5 | Export | `operator<<(ostream&, const Profile&)`; `FileManager::export_profile` | ServiceTests |
| X1 | Roll numbers | `RollNumber` | CoreTests |
| X2 | Notices | `NoticePost`; `PostFactory` permission; pinned banner; notification to everyone | IntegrationTests |
| X4 | Lost and Found | `LostFoundPost::claim`; `LostFoundPostCard` | ModelTests |
| X5 | Society pages | `SocietyAccount`; `Group` (society); `SocietyScreen` | ServiceTests |
| X6 | Study groups | `Group` + `GroupRole`; `GroupScreen` | Model + Service |
| X8 | Streaks and badges | `Account::record_post`; `Badge` family; `BadgeCatalog` | ModelTests |

---

## 8. Integration rules (section 7) and course techniques (6.14)

### Integration rules

Each rule has its own test in [tests/IntegrationTests.cpp](tests/IntegrationTests.cpp).

| Rule | How |
|---|---|
| Deleted post: comments, likes, tags, notifications and picture go | `PostManager::destroy` publishes `PostDeleted`; the `Post` destructor deletes comments; `delete_unused_images` |
| Deleted account: posts, comments, follows, chats and memberships go; counts change | `AccountDeleted` → `PostManager::purge_user`, `ChatManager`, `GroupManager`, `NotificationManager`; `Account::forget` |
| Block: both people disappear everywhere; the follow ends | `Account::block` + `is_hidden_from`, asked by feed, explore, search, chats and notifications |
| Private: every screen asks the same rule | `Account::content_visible_to`, via `UserManager::can_see_content` and `PostManager::can_view` |
| Like, comment, follow → notification, badge, log line | events → `NotificationManager` and `ActivityLogger` |
| Accepted request: counts, feed and notification together | `UserManager::accept_request` |
| Notice: pinned for everyone, one notification each | `NoticePost::is_pinned`; `NoticePublished` |
| Every change is marked and saved, and saved on exit | `mark_changed()`; `Application::save_changed` / destructor |
| Theme change redraws every screen in the same frame | widgets read `Theme::get()` while drawing and never cache colours |

### Course techniques

| Technique | Where to point the examiner |
|---|---|
| Private data, constructors, validated setters | `Account`, `Post` kinds, `Comment`, `Group` |
| `const` member functions | every getter; `Profile` counts; `draw() const` everywhere |
| `static` members | `next_id_` of every record class; `Theme::current_`; `TextBox::focused_`; `Input` |
| `this` and method chaining | `FilterChain::grayscale(...).brightness(...)`; `Filter::set_strength` returns `*this` |
| Copy constructor, assignment, deep copy | `Picture` (rule of five), `FilterChain` (rule of three, `clone()`) |
| Operator overloading | `Time` operators; `Post::operator<`; `CarouselPost::operator[]`; `Filter::operator()`; `FeedOrder::operator()`; `SearchResult::operator<`; `RollNumber==` |
| Non-member / friend operators | `operator<<` for `Time`, `Config`, `Profile`, `RollNumber`; `operator>>` for `Config`; friend comparisons |
| Functors | `FeedOrder` family, `Filter` family |
| Composition / aggregation | `Post` owns `Comment`s; `Comment` owns replies; `Chat` owns `Message`s; `Profile` refers to an account and its posts; `Group` holds member Ids |
| Inheritance and constructor chaining | Account, Post, Message, Notification, Badge, Filter, Widget, Screen, PostCard, MessageBubble, Action families |
| Polymorphism and abstract classes | `Serializable`, `Post::type()`, `Notification::describe()/target()`, `Badge::is_earned()`, the `PostCard` draw loop |
| Dynamic memory and ownership | every manager owns `new`-ed records and says so in its header; `ScreenManager` owns the screen stack; `ImageStore` owns textures |
| Exceptions | `AppError` hierarchy; `ScreenManager::attempt` shows them as toasts; `FileError` at startup |

---

## 9. What is not included

These items are **optional** in the handbook. Their screen elements are left out, which section 2 allows without losing marks:

- the story row and viewer (S1–S4);
- events and the Events column (X3);
- saved collections (P8), archive/pin (P9), scheduled posts (P10);
- drafts (C5), load more (F5), report (I5), context menu (I6);
- share (I4), highlights (R5), recent searches (Q3), suggested people (Q4);
- unsend/react (M4), message requests (M5), usage reminder (T5), backup (D4);
- time capsule (X7), calm mode (X9), and every bonus item (section 9).

The bell's unread count is shown because it is cheap, but optional feature F6 (the bar *hearing* about new notifications) is not claimed.

**Other notes:**

- **Password hashing** is FNV-1a with the username as salt. That is fine for the course; bonus item B6 would replace it.
- **Fonts:** the app uses Windows' Segoe UI at run time if it is installed. To ship a font, add `resources/fonts/ui.ttf` and `ui_bold.ttf` and credit them.
- **raylib version:** premake downloads raylib's `master` branch, so a future change upstream could break the build. Before submitting, generate the solution once and include `build/external/raylib-master` in the zip, so the marker builds without a download.

---

## 10. Testing

| What | How |
|---|---|
| Unit and integration tests | `FASTagramTests` (premake project). 49 tests, 346 checks: `CoreTests.cpp`, `ModelTests.cpp`, `ServiceTests.cpp`, `IntegrationTests.cpp`. `TestWorld.h` wires the managers exactly as `Application` does. |
| Screen check | `OOP_Project --data <tmp> --screenshots <dir>` saves 24 screenshots (light, dark, overlay, wide window). |
| Damage check | Truncate a `.dat` file and start the app: a dialog names the file, it becomes `*.damaged`, and the app continues. |
| Static checks run in review | strict C++17 (`-std=c++17 -Wpedantic -Wshadow`, zero warnings), the layer rule (grep), one class per file and file name = class name. |

Run a subset of the tests by name: `FASTagramTests Rule:` or `FASTagramTests X6`.

---

## 11. Viva preparation and a suggested split

The handbook grades individual contribution and questions every line. A split along module lines keeps each person's share coherent:

| Member | Owns | Main files |
|---|---|---|
| 1. Accounts and data | A1–A7, R1–R6, Q1, D1–D3, X1, X5, X6 | core/*, `Account` family, `FollowRequest`, `Group`/`GroupRole`, `UserManager`, `GroupManager`, `SearchEngine`, `FileManager`, `Application` |
| 2. Posts and interaction | P1–P7, C1–C4, I1–I3, I7, F1, F2, F4, X2, X4, X8 | `Post` family, `Comment`, `Likeable`, `Filter` family, `Picture`, `Badge` family, `Profile`, `PostManager`, `DeletePostAction`, `FeedOrder` family, `ImageStore`, `ui/views/*Card*` |
| 3. Interface, chat and notifications | F3, T1–T4, M1–M3, M6, N1–N3 | `ui/*` (widgets, screens, actions), `Message` family, `Chat`, `Notification` family, `ChatManager`, `NotificationManager`, `ActivityLogger`, `Theme` |

Questions each member should be able to answer:

- Why does `Post` delete its copy constructor? Why does `Picture` define all five special members?
- Where is the type tag turned into a class, and what happens on an unknown tag?
- Walk through what happens, file by file, when someone likes a post.
- Why is navigation deferred in `ScreenManager`? What would break otherwise?
- How does the feed draw six kinds of post without a type check? (The `PostCard` base and the factory.)
- Why are follow lists not in users.dat? (They are relations between records, saved by Id in follows.dat.)
- Where is the one visibility rule, and who calls it?
