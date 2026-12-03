# FASTagram codebase guide

This guide explains how FASTagram is built, where every feature of the project
handbook lives, and why the code is shaped the way it is. Read it before the
viva: every examiner question about "where" or "why" should be answerable from
here, and the file names below take you straight to the code.

- **Size:** about 21,000 lines of C++17 in 156 headers and 143 source files.
- **Scope:** all 54 Core features; the Advanced features **P8** Save and collect, **Q3** Recent searches, **F6** Unread badge and **I5** Report; and the bonus items **B2** Messages between two computers, **B6** Strong password hashing, **B7** Encrypted data files, **B8** Rich text with inline links and **B9** Operating-system notifications. See [What is not included](#9-what-is-not-included) for the rest.
- **Class diagram:** [docs/ClassDiagram.svg](docs/ClassDiagram.svg), one page with the main families (open it in a browser to print).
- **No `std::vector`:** every list in the program is an `Array<T>` ([src/core/Array.h](src/core/Array.h)), the project's own dynamically allocated container (see section 5).
- **Status:** builds with MinGW-w64 (GCC, `-Wshadow`) with no warnings in our code. The crypto, search, rich-text, `Array` and network classes were checked against published test vectors and a two-computer test over a real socket (section 10).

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
10. [Checking it works](#10-checking-it-works)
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
- `OOP_Project --data <folder>` uses another data folder, so two copies can run side by side on one computer to try messages between two computers (B2).

**Keyboard:** Esc goes back, Ctrl+N opens a new post, F11 toggles full screen, and F1 toggles the layout overlay.

---

## 2. The five layers (and the platform wrappers)

```
app       Application, main.cpp            creates everything, runs the loop
ui        widgets, views, actions, screens what you see and click (raylib)
services  managers                         rules that involve many objects, files
models    Account, Post, Comment, ...      the data classes; no raylib, no ui
core      Time, Array, BinaryIO, Session…  small value classes and helpers
platform  TcpSocket, SecureRandom, ...     the only files that include <windows.h>
```

**The rule (section 4):** a layer includes only the layers below it. This was checked with `grep` during review:
- `platform` and `core` include nothing above them (`platform` uses only `core/Array.h`);
- `models` never includes `raylib.h`, `services`, `ui` or `app`;
- `services` never includes `ui` or `app`;
- `ui` never includes `app`.

The rule has three useful consequences:

- **Managers work without a window.** Nothing in `core`, `models` or `services` draws, so the rules can be explained and changed without touching any screen.
- **Models cannot draw.** Drawing lives in matching *view classes*: `PhotoPost` is drawn by `PhotoPostCard`. This is the "stronger design" of section 4; README.txt states that we chose it.
- **Modules do not include each other.** Interaction and notifications need each other. Instead of including each other, managers *announce events* on an `EventBus` and others *listen* (see section 4 below).
- **Windows stays in one corner.** `windows.h` and raylib both define names such as `Rectangle` and `CloseWindow`, so they can never meet in one file. Every operating-system call (sockets, the random generator, DPAPI, tray notifications) sits in `src/platform`, behind a header that mentions neither.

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
   - `NotificationManager::on_event` creates a `LikeNotification` and adds one to the unread count. The Notifications screen reads that count.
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

### Saving and loading (D1, B7)

- **Save:** for each record, `BinaryIO::write_record` writes the **type tag**, the **record size**, and the bytes the object writes about itself (`Serializable::write`). The records start with `FTG1`, the version and the record count. `FileManager::save_binary` writes them to memory, **seals** them with `DataCipher` (ChaCha20 + HMAC-SHA256, B7), writes `name.tmp` and renames it over the old file.
- **Load:** `FileManager::load_binary` checks the seal's tag first (a changed byte means "damaged"), decrypts, and hands the plain records to the manager. Read the header, then for each record `read_record` gives the tag and the bytes. A **factory** (`PostFactory::create(tag)`) makes the right derived class, and the object reads itself (`read_into`). If the bytes are not used up exactly, the file is damaged. Records refer to each other by Id, never by pointer.
- **Older files:** a file that still starts with plain `FTG1` (saved before B7) is read as it is and saved encrypted the next time.

### Sending a message to another computer (B2)

1. One person opens **Settings → Connect computers** and presses *Wait for a connection* (`NetworkLink::listen`); the other types that computer's address and presses *Connect* (`NetworkLink::connect`). Both sockets are non-blocking and `Application::frame` calls `NetworkLink::update()` once a frame, so the window never freezes.
2. Each side sends `HELLO username display-name`. `UserManager::ensure_remote` finds or creates a **`RemoteAccount`** for the other person: one more derived account, like the bot. It cannot sign in here (`can_sign_in()` is false) and its subtitle names the computer.
3. The chat screen sends as usual through `ChatManager::send_text`, which announces `MessageSent`. `NetworkLink` is a **listener**: when the signed-in person writes to the connected `RemoteAccount`, it sends `MSG id text`. The chat code never mentions the network.
4. The other side hands the text to `ChatManager::receive_remote` and answers `ACK id`; the sender's message becomes **Delivered** (`Chat::mark_delivered`). Opening the chat announces `ChatSeen`, the link sends `SEEN`, and the sender's messages become **Seen**: the same `MessageStatus` steps as M3.
5. Messages written while disconnected stay *Sent* and go out after the next hello (`ChatManager::undelivered`).

---

## 5. Every class, folder by folder

### core — value classes and helpers ([src/core](src/core))

| Class | Responsibility | Course technique |
|---|---|---|
| `Array<T>` | **The program's one list.** Owns one block from `::operator new`; builds elements with placement new, destroys them explicitly, returns the block with `::operator delete`. `push_back`, `insert`, `erase`, `operator[]`, `at()` (range-checked), pointer iterators so `std::sort`/`std::find` work | **dynamic memory, rule of five** (deep copy, move steals the block), templates; replaces every `std::vector` |
| `Time` | Seconds since 1970; `label()` gives "5 min ago", "Yesterday", "12 Mar"; `day_number()` for streaks | value class, friend operators `- + < > <= >= == !=`, `<<` (P7) |
| `RollNumber` | Validates `i26-1234` (campus letter, year, dash, serial) | value class that validates itself (X1) |
| `Session` | Who is signed in; up to 3 open accounts; `switch_to()` | no global variable (A2, A7) |
| `Theme` | All colours; one static instance; `toggle()` | static members (T1) |
| `TextParser` | Splits text into plain runs, #hashtags, @mentions and web links, with **bold** / *italic* marks and `[label](target)` links; `plain()` strips the marks | the one parser (P6, Q2, B8) |
| `SearchTerm`, `Match` | What was typed, normalised once; `term == field` says whether a field matches, `term.match(field)` how well; matches rank with `Match`'s `<` | value classes with comparison operators (Q1) |
| `Sha256` | SHA-256 and HMAC-SHA256, written for the project (checked against the FIPS and RFC 4231 test vectors) | B6, B7 |
| `PasswordHash` | Salted PBKDF2-HMAC-SHA256 (20,000 rounds) stored as `pbkdf2-sha256$rounds$salt$hash`; still checks old FNV hashes, which `UserManager::log_in` upgrades | value class (A2, B6) |
| `ChaCha20`, `DataCipher` | The stream cipher of RFC 8439 and the file seal: `FTE1`, a nonce, the ciphertext, then an HMAC tag | B7 |
| `BinaryIO` | Fixed-size numbers, strings (length + characters), the file header, records (tag + size + bytes) | section 5 rules |
| `Serializable` | Abstract `write()`/`read()` every saved model implements | abstract interface (D1) |
| `Config` | `config.txt` key=value settings; `operator<<` and `operator>>` | non-member stream operators (D2) |
| `Picture` | Raw RGBA pixels: crop, resize, circle mask | **rule of five**: deep copy, move, destructor (C3) |
| `AppEvent`, `EventListener`, `EventBus` | Events carry Ids; listeners subscribe; the bus delivers | listener pattern (N3, section 7) |
| `AppError` → `ValidationError`, `PermissionError`, `FileError` | Expected errors, caught in one place and shown to the user | exception hierarchy (D3) |

### platform — operating-system wrappers ([src/platform](src/platform))

| Class | Responsibility |
|---|---|
| `TcpSocket` | Non-blocking TCP over Winsock; owns its handle (move-only, closes in the destructor) (B2) |
| `SecureRandom` | Bytes from `BCryptGenRandom`, for salts, nonces and the data key (B6, B7) |
| `KeyProtector` | Seals the data key with Windows DPAPI, so `data.key` only opens for the same Windows user (B7) |
| `DesktopNotifier` | One tray icon; shows balloon / Action Center notifications; owns the icon (B9) |

### models — the data ([src/models](src/models))

**Accounts (A1–A7, X1, X5, M6)**
- `Account` (abstract) keeps private data. Its constructor checks every sign-up rule before taking an Id, and its setters validate. Static `follow`/`unfollow`/`block` keep both accounts consistent. `content_visible_to()` and `is_hidden_from()` are **the one visibility rule**. It also holds the streak. Its virtual permissions are `can_post_notice()`, `can_delete_post()`, `can_delete_comment()`, `badge()`, `subtitle()` and `is_bot()`.
- `StudentAccount` (has a `RollNumber`), `FacultyAccount`, `SocietyAccount`, `AdminAccount`, `BotAccount` (with `reply_to()`) and `RemoteAccount` (a person on another computer, B2) each chain their constructor to `Account(...)` and override what differs.
- More virtual questions answered by each kind instead of type checks in the screens: `has_society_page()` and `page_description()` (X5), `has_roll_number()` and `roll_number_text()` (X1, Q1), `can_review_reports()` (I5, Admin only), `is_remote()` and `can_sign_in()` (B2).
- The password is a `PasswordHash` (B6), never the password itself.
- `Account::create(tag)` (a static factory on the base class) turns a saved tag into the right class.
- `FollowRequest` moves Pending → Accepted or Pending → Declined only (R6).

**Posts (P1–P7, X2, X4)**
- `Post` (abstract) derives from `Likeable` and `Serializable`. It **owns its comments** (copying is deleted). `operator<` orders by time. `validate_caption()` is virtual, so each kind can tighten it.
- `PhotoPost`, `TextPost` (1–280 characters), `CarouselPost` (1–5 pictures, `operator[]` with a range check), `PollPost` (2–4 options, one vote per user), `NoticePost` (pinned) and `LostFoundPost` (Open → Claimed by the poster only).
- `PostDraft` (its own header, `PostDraft.h`) is what the new-post form collects; `PostFactory` is **the one place** that decides the class. It also asks the account whether it may post a notice.
- `Comment` derives from `Likeable` and **owns its replies**, so the same code handles every nesting level (I2, I3).
- `Likeable` is the like list shared by posts and comments.
- `Profile` is an account plus its posts, by reference (composition). Its counts are const functions, and `operator<<` writes the export (R1, D5).
- `SavedCollection` (P8) holds **post Ids, never copies**; `toggle()` saves or unsaves. Saved to saved.dat.
- `Report` (I5) is a small value class (post, reporter, reason, time) that writes and reads its own line of reports.txt with `<<` and `>>`.
- `RecentSearches` (Q3) keeps at most 8 `SearchTerm`s, newest first; a repeat moves to the front. **The history bounds itself.**

**Messages (M1–M3)**
- `Message` (abstract, with the static factory `Message::create(tag)`), `TextMessage` and `PhotoMessage`.
- `MessageStatus`: Sent → Delivered → Seen, forward only; `label()` decides what is shown (M3).
- `Chat` owns its messages and computes `summary_for()` and `unread_for()` (M1).

**Notifications (N1)**
- `Notification` (abstract) has virtual `describe()` (its own sentence) and `target()` (where a click goes).
- `PostNotification` stores a post Id; `LikeNotification`, `CommentNotification` and `NoticeNotification` derive from it.
- `FollowNotification`, `FollowRequestNotification` and `FollowAcceptedNotification`, plus the static factory `Notification::create(tag)` and the `NotificationTarget` struct (its own header, `NotificationTarget.h`).

**Groups (X5, X6)**
- `Group` holds member Ids with a `GroupRole` (aggregation, no copies). A society group is open; a study group is private.
- `GroupRole` (None/Member/Moderator/Owner) answers `can_post()`, `can_delete_any_post()`, `can_add_members()` and `can_change_roles()`: **permissions travel with the role**.

**Badges (X8)**
- `Badge` (abstract) has `is_earned(const Profile&)`.
- `FirstPostBadge` and `StreakBadge(days)` **each decide for themselves**, with no ladder of if statements.

**Filters (C4)**
- `Filter` (abstract) is a **functor**: `void operator()(Picture&) const`. `set_strength()` returns `*this`.
- `GrayscaleFilter`, `BrightnessFilter`, `ContrastFilter` and `BlurFilter`.
- `FilterChain` owns its filters (**rule of three** through `clone()`) and chains: `chain.grayscale(1).brightness(0.2)`. `apply()` works on a deep copy.

### services — managers and rules across objects ([src/services](src/services))

| Class | Responsibility | Files |
|---|---|---|
| `UserManager` | Accounts, sign up and log in, the follow graph and requests, block/mute/restrict, delete account (publishes `AccountDeleted` first) | users.dat, follows.dat, users_index.txt |
| `PostManager` | Posts and comments, feeds, edit/delete/undo, likes, comments, votes, claims, the restrict rule for comments; each person's `SavedCollection` (P8), emptied of a post when the post is destroyed | posts.dat, comments.dat, saved.dat |
| `DeletePostAction` / `UndoableAction` | The action object with a take-back (I7) | |
| `FeedOrder` → `NewestFirstOrder`, `MostLikedOrder`, `FollowingOnlyOrder` | Feed orders as **functors** (`operator()`), swappable (F4) | |
| `ChatManager` | Chats, sending, delivery states, bot replies (M1–M3, M6); messages from another computer (`receive_remote`, `deliver_remote`, `seen_by_remote`, B2) | messages.dat |
| `NetworkLink` | Listener + two `TcpSocket`s: hello, `MSG`/`ACK`/`SEEN` frames, the offline queue (B2) | |
| `NotificationManager` | Listens to events, creates notifications, keeps the unread count together with the list (N1, N2). Announces `UnreadChanged` when a count changes (F6) and `NotificationAdded` with the sentence (B9) | notifications.dat |
| `ReportQueue` | The Admin's report queue (I5): one report per person per post; only `can_review_reports()` accounts may read it, dismiss or remove the post; listens for deleted posts and accounts | reports.txt |
| `ActivityLogger` | Listens to events, writes activity.log (N3) | activity.log |
| `SearchEngine` | People, posts and tag search through `SearchTerm`/`Match`; `match_person()` is the one people rule every search box uses (roll numbers through `RollNumber`'s `==`); the tag index (Q1, Q2); each person's `RecentSearches` (Q3) | tags.txt, recent_searches.txt |
| `GroupManager` | Society groups (created on `AccountCreated`) and study groups (X5, X6) | groups.dat |
| `BadgeCatalog` | Owns the badges and asks each one | |
| `ImageStore` | Every texture and picture file; save, list, delete only its own files (C2) | resources/images |
| `FileManager` | The data folder; atomic, **encrypted** binary save (B7); every text format; quarantine of damaged files (D1–D3, D5) | data.key |
| `SampleData` | Draws the sample pictures in code and fills an empty campus | |
| `AppContext` | A bundle of references to the services, handed to every screen | |

### ui — what you see ([src/ui](src/ui))

- **Frame helpers:** `Input` (the one mouse; click consuming, clip, block, cursor, tooltip), `Layout` (480 px centred column, bars, F1 overlay), `Typography` (fonts, wrapping), `Icons` (every icon drawn in code), and `Paint` (panels, pills, pictures).
- **Widgets:** every control derives from **`Widget`**. Its `update()` does hover, the hand or text cursor and the tooltip once for all controls (T2).
  - `Button`, and `IconButton` and `Chip` (both derive from Button);
  - `TextBox` (one focused box at a time, held in a static member), `Toggle`, `Slider`, `ScrollView`, `Avatar`;
  - `LinkText`: rich text built on `TextParser`: clickable #tags, @names and web links, **bold** and *italic* runs (B8). Every click goes to `ScreenManager::follow_link`, the one place that opens a tag, a profile or (after asking) the browser;
  - `Modal` (confirm, prompt, alert, choices) and `Toast` (T4).
- **Views:**
  - **`PostCard`** draws the parts every post shares; `PhotoPostCard`, `TextPostCard`, `CarouselPostCard`, `PollPostCard`, `NoticePostCard` and `LostFoundPostCard` draw the body and the grid tile.
  - `PostCard::create()` (static factory) picks the card class. `PostList` (a feed) and `PostGrid` (3 columns) draw cards **through the base class**: one loop for every kind, and the same draw is used by the feed and the grid (F1, F2).
  - **`MessageBubble`** → `TextBubble`, `PhotoBubble`, with the static factory `MessageBubble::create()` (M2).
  - `UnreadBadge` (F6): a **listener** that remembers the counts `NotificationManager` announces; the bell draws from it and never asks the manager.
- **`DesktopAlerts`** (B9): a listener owned by `ScreenManager`. While the window is in the background it turns `NotificationAdded` and `MessageSent` for a signed-in account into an operating-system notification through `DesktopNotifier`. Settings has a switch for it (saved in config.txt).
- **Actions:** `Action` → `BackAction`, `NewPostAction`, `FullscreenAction` and `OverlayAction`. Shortcuts and on-screen controls run the **same objects** (T3).
- **Screens:** `Screen` (abstract, virtual destructor) and **`ScreenManager`**, which owns the five tab screens and the stack (F3), plus:

| Screen | Handbook screen | Features |
|---|---|---|
| `LoginScreen` | 01 | A2, A7 (adding an account) |
| `SignUpScreen` | 01 (Create an account) | A1, A3, X1 |
| `HomeScreen` | 02 | F1, F4, X2 (pinned notice) |
| `ExploreScreen` | 03 | F2, Q1, Q2, Q3 (recent searches while the box is empty) |
| `NewPostScreen` | 04 | C1–C4, P1–P4, X2, X4 |
| `PostDetailScreen` | 05 | I1–I3, P5, P6 |
| `ProfileScreen` | 06 | R1, R2, R4, A5, X8, D5, P8 (Posts / Saved tabs on your own profile) |
| `ChatListScreen`, `ChatScreen` | 08 | M1–M3, M6 |
| `NotificationScreen` | 09 | N1, N2 |
| `CampusBoardScreen` | 10 | X2, X4 |
| `SettingsScreen` | 11 | T1–T3, A5, A7, B9 switch; rows for reports (Admins) and Connect computers |
| `ReportsScreen` | Admin queue | I5 |
| `NetworkScreen` | Connect computers | B2 |
| `SocietyScreen` | 12 | X5 |
| `PeopleListScreen` | followers, following, members | R3 (one class, several lists), X5, X6 |
| `EditProfileScreen` | Edit form | A4, A5, A6 |
| `AccountSwitcherScreen`, `FollowRequestsScreen`, `GroupsScreen`, `GroupScreen`, `TagScreen` | | A7, R6, X6, Q2 |

### app ([src/app](src/app))

**`Application`** owns everything. Its members are declared in dependency order, so they are built in that order and destroyed in reverse. `ScreenManager` is a `unique_ptr` so that it is destroyed *before* the window closes, because screens release GPU textures.

`Application` subscribes the listeners (posts, chats, network, groups, search, reports, notifications, then the log), loads the data (reporting damage in one dialog), seeds the sample campus, runs the loop and saves on exit.

---

## 6. Data files

All files live in `data/`.

**Binary files** (`.dat`) are written through `FileManager::save_binary` (temp file + rename). On disk every one is sealed (B7):

```
on disk: 'F' 'T' 'E' '1' | nonce (12 bytes) | ChaCha20(records) | HMAC-SHA256 tag (32 bytes)
         keys: encryption key and MAC key derived from the 32-byte key in data.key

inside:
header:  'F' 'T' 'G' '1' | version (u32) | record count (u32)
record:  type tag (u8)   | record size (u32) | the object's own bytes
         numbers fixed size, strings = length (u32) + characters,
         lists = count (u32) + each element, links between records = Ids
```

| File | Contents |
|---|---|
| users.dat | every account; tag = `AccountType` (1 Student … 5 Bot, 6 Remote) |
| follows.dat | follow pairs (header count), then follow requests as records, then blocks, mutes and restricts |
| posts.dat | every post; tag = `PostType` (1 Photo … 6 LostFound) |
| comments.dat | per post: post Id, count, comment records (each with its nested replies) |
| messages.dat | chat records, each holding its message records (tag = `MessageType`) |
| notifications.dat | tag = `NotificationKind` |
| groups.dat | society member lists and study groups, tag = `GroupKind` |
| saved.dat | one `SavedCollection` record per person (P8) |
| data.key | not a record file: the 32-byte data key, sealed by Windows DPAPI for this Windows user (B7) |

**Text files:**

| File | Contents |
|---|---|
| config.txt | `theme`, `window_width`, `window_height`, `usage_limit_minutes`, `desktop_notifications`, `next_id.<kind>`; read first |
| users_index.txt | `username roll_number id` per line |
| tags.txt | `#tag id id id`; rebuilt from the posts if missing or damaged |
| activity.log | one appended line per important action |
| export_<username>.txt | the profile summary (Profile → Export summary) |
| reports.txt | the Admin report queue: `id post reporter reason time`, one tab-separated line each (I5) |
| recent_searches.txt | `account-id<TAB>term<TAB>term...`, at most 8 terms each (Q3) |

**Damage (D3):** any failed read throws. `Application::load_part` catches it as a `FileError`, renames the files to `*.damaged` so saving cannot overwrite them, continues with empty data, and shows every problem in one dialog at startup.

**Ids (D1):** each class has a static `next_id_`. After loading, it becomes the larger of "highest loaded Id + 1" and `config.txt`'s `next_id.<kind>`.

---

## 7. Feature map: handbook Id to code

| Id | Feature | Main code |
|---|---|---|
| A1 | Sign up | `Account` constructor and validators; `UserManager::sign_up_*`; `SignUpScreen` |
| A2 | Log in / out | `Account::check_password` (a salted PBKDF2 `PasswordHash`, B6); `Session`; `LoginScreen`; `ScreenManager::log_out` |
| A3 | Account types | `StudentAccount`, `FacultyAccount`, `SocietyAccount`, `AdminAccount` |
| A4 | Edit profile | validated setters; `UserManager::edit_profile`; `EditProfileScreen` |
| A5 | Private account | `Account::content_visible_to`; `UserManager::set_private` |
| A6 | Delete account | `UserManager::delete_account` → `AccountDeleted` → every manager purges |
| A7 | Switch account | `Session::switch_to`; `AccountSwitcherScreen`; `LoginScreen(adding)` |
| P1–P4 | Post kinds | `PhotoPost`, `TextPost`, `CarouselPost::operator[]`, `PollPost::vote` |
| P5 | Edit and delete | `Account::can_delete_post` (virtual); `PostManager::edit_caption/delete_post` |
| P6 | Hashtags and mentions | `TextParser`; `LinkText`; links open `TagScreen` / profile |
| P7 | Time labels | `Time::label` + operators |
| F1 | Home feed | `PostManager::home_feed`; `PostList` draws through `PostCard*` |
| F2 | Explore grid | `PostManager::explore`; `PostGrid` uses `draw_tile` |
| F3 | Screens and back | `Screen`, `ScreenManager` (stack, deferred changes, Esc) |
| F4 | Sorting | `FeedOrder` functors |
| C1 | New post | `NewPostScreen` → `PostDraft` → `PostFactory` |
| C2 | Pick a picture | drag-and-drop or the `resources/images/art` folder; `ImageStore::save_picture` copies into `posts/` |
| C3 | Crop and preview | `Picture` deep copies; `cropped_square`; Cancel drops the copy |
| C4 | Filters | `Filter` functors; `FilterChain` chaining |
| I1 | Like | `Likeable`; heart pop; double-click on pictures |
| I2 | Comments and replies | `Comment` owns replies; `PostDetailScreen` (collapse, delete) |
| I3 | Comment likes | `Comment : Likeable` |
| I7 | Undo delete | `DeletePostAction`; toast with Undo |
| R1 | Profile | `Profile`; `ProfileScreen` (counts, grid, badges) |
| R2 | Follow | `Account::follow` (both sides) |
| R3 | People lists | `PeopleListScreen` (one class, three modes, search box) |
| R4 | Block, mute, restrict | `Account::block`; `has_muted` in the feed; `PostManager::comment_visible` |
| R6 | Follow requests | `FollowRequest` states; `FollowRequestsScreen` |
| Q1 | Find people | `SearchEngine::find_people` and `match_person`; `SearchTerm ==`, `Match <`, `RollNumber ==` |
| Q2 | Find posts and tags | `SearchEngine::find_posts/posts_with_tag`; tags.txt |
| M1 | Chat list | `Chat::summary_for/unread_for`; `ChatListScreen` |
| M2 | Chat screen | `MessageBubble` family; `ChatScreen` |
| M3 | Delivery status | `MessageStatus`; label under my last message |
| M6 | Practice partner | `BotAccount::reply_to`; `ChatManager::update`; the bot follows back |
| N1 | Notifications | `Notification` family; `NotificationManager::on_event`; `NotificationScreen` |
| N2 | Read state | `mark_read`, `mark_all_read`, `clear` keep the count with the list |
| N3 | Activity log | `ActivityLogger` listens |
| T1 | Theme | `Theme` static instance; Settings toggle; saved in config.txt |
| T2 | Window behaviour | `Layout` column; `Widget::update` (hover, cursor, tooltip); min 360×640 |
| T3 | Shortcuts | `Action` objects bound in `ScreenManager` and used by Settings and the tab bar |
| T4 | Toasts and dialogs | `Toast`, `Modal` |
| D1 | Binary files | `Serializable`, `BinaryIO` records, factories, `FileManager` |
| D2 | Text files | `Config` operators; `FileManager` text formats |
| D3 | Startup check | `FileError`; `Application::load_part`; one dialog |
| D5 | Export | `operator<<(ostream&, const Profile&)`; `FileManager::export_profile` |
| X1 | Roll numbers | `RollNumber` |
| X2 | Notices | `NoticePost`; `PostFactory` permission; pinned banner; notification to everyone |
| X4 | Lost and Found | `LostFoundPost::claim`; `LostFoundPostCard` |
| X5 | Society pages | `SocietyAccount`; `Group` (society); `SocietyScreen` |
| X6 | Study groups | `Group` + `GroupRole`; `GroupScreen` |
| X8 | Streaks and badges | `Account::record_post`; `Badge` family; `BadgeCatalog` |

**Advanced features chosen**

| Id | Feature | Main code |
|---|---|---|
| P8 | Save and collect | `SavedCollection` (post Ids); `PostManager::toggle_save/saved_posts`; bookmark on `PostCard`; Saved tab in `ProfileScreen` |
| Q3 | Recent searches | `RecentSearches` (bounded to 8); `SearchEngine::remember/recent`; rows in `ExploreScreen` |
| F6 | Unread badge | `NotificationManager::announce_changes` → `UnreadChanged`; `UnreadBadge` listener; the bell's `IconButton::set_badge` |
| I5 | Report | `Report`, `ReportQueue` (reports.txt); "Report post" in the post menu; `ReportsScreen` for Admins (`can_review_reports()`) |

**Bonus items** (no outside libraries; Windows APIs only)

| Id | Feature | Main code |
|---|---|---|
| B2 | Messages between two computers | `TcpSocket`, `NetworkLink`, `RemoteAccount`, `ChatManager::receive_remote`; `NetworkScreen` |
| B6 | Strong password hashing | `Sha256`, `PasswordHash` (PBKDF2-HMAC-SHA256, random salt), `SecureRandom`; old hashes upgraded at log-in |
| B7 | Encrypted data files | `ChaCha20`, `DataCipher`, `KeyProtector` (DPAPI); `FileManager::save_binary/load_binary` |
| B8 | Rich text with inline links | `TextParser` (bold, italic, `[label](target)`, bare links); `LinkText`; `Typography` italic faces; `ScreenManager::follow_link` |
| B9 | Operating-system notifications | `DesktopNotifier` (tray icon), `DesktopAlerts` listener; `NotificationAdded` event; Settings switch |

---

## 8. Integration rules (section 7) and course techniques (6.14)

### Integration rules

| Rule | How |
|---|---|
| Deleted post: comments, likes, tags, notifications, saved entries, reports and picture go | `PostManager::destroy` publishes `PostDeleted` and empties the saved collections; the `Post` destructor deletes comments; `ReportQueue` listens; `delete_unused_images` |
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
| Copy constructor, assignment, deep copy | `Array<T>` and `Picture` (rule of five), `FilterChain` (rule of three, `clone()`); `TcpSocket` and `DesktopNotifier` forbid copying because they own an OS handle |
| Operator overloading | `Time` operators; `Post::operator<`; `CarouselPost::operator[]`; `Array::operator[]`; `Filter::operator()`; `FeedOrder::operator()`; `RollNumber==`; `SearchTerm==`, `Match<`; `RecentSearches::operator[]` |
| Non-member / friend operators | `operator<<` for `Time`, `Config`, `Profile`, `RollNumber`, `Report`, `RecentSearches`; `operator>>` for `Config`, `Report`, `RecentSearches`; friend comparisons |
| Functors | `FeedOrder` family, `Filter` family |
| Composition / aggregation | `Post` owns `Comment`s; `Comment` owns replies; `Chat` owns `Message`s; `Profile` refers to an account and its posts; `Group` holds member Ids |
| Inheritance and constructor chaining | Account, Post, Message, Notification, Badge, Filter, Widget, Screen, PostCard, MessageBubble, Action families |
| Polymorphism and abstract classes | `Serializable`, `Post::type()`, `Notification::describe()/target()`, `Badge::is_earned()`, the `PostCard` draw loop |
| Dynamic memory and ownership | `Array<T>` owns its block (`operator new`, placement new, explicit destruction); every manager owns `new`-ed records and says so in its header; `ScreenManager` owns the screen stack; `ImageStore` owns textures |
| Templates | `Array<T>`; `ReportQueue::remove_if` and `NotificationManager::remove_if` take any predicate |
| Exceptions | `AppError` hierarchy; `ScreenManager::attempt` shows them as toasts; `FileError` at startup |

---

## 9. What is not included

These items are **optional** in the handbook. Their screen elements are left out, which section 2 allows without losing marks:

- the story row and viewer (S1–S4) and highlights (R5);
- events and the Events column (X3);
- archive/pin (P9), scheduled posts (P10), drafts (C5), load more (F5);
- share (I4), context menu (I6), suggested people (Q4);
- unsend/react (M4), message requests (M5), usage reminder (T5), backup (D4);
- time capsule (X7), calm mode (X9);
- bonus items B1 (video), B3 (Urdu), B4 (colour emoji), B5 (webcam) and B10 (native file picker). The five bonus items built add up to 32, above the 30 that count.

**Other notes:**

- **Password hashing (B6)** uses 20,000 PBKDF2 rounds: about 30 ms per log-in in a Release build and about 0.3 s in an unoptimised Debug build. Raise `PasswordHash::kRounds` for more strength; old hashes keep working because the rounds are stored with each hash.
- **The data key (B7)** is sealed for the current Windows user. Copying `data/` to another computer or user therefore cannot be read there; the startup dialog says so, the files are kept as `*.damaged`, and a fresh campus starts. Copy the project **without** `data/` when handing it in.
- **B2 and the firewall:** the first *Wait for a connection* makes Windows ask whether FASTagram may use the network. Allow it on private networks. Both computers must be on the same network (or use 127.0.0.1 with two copies and `--data`).
- **Fonts:** the app uses Windows' Segoe UI (regular, semibold, italic) at run time if it is installed. To ship a font, add `resources/fonts/ui.ttf`, `ui_bold.ttf`, `ui_italic.ttf` and `ui_bold_italic.ttf` and credit them.
- **raylib version:** premake downloads raylib's `master` branch, so a future change upstream could break the build. Before submitting, generate the solution once and include `build/external/raylib-master` in the zip, so the marker builds without a download.

---

## 10. Checking it works

| What | How |
|---|---|
| Damage check | Change one byte of a `.dat` file and start the app: the seal's tag no longer matches, a dialog names the file, it becomes `*.damaged`, and the app continues. |
| Fresh start | Delete the `data/` folder (or run with `--data <new folder>`): the sample campus is created again, encrypted. |
| Crypto | `Sha256` matches FIPS 180-4 ("abc", empty, two-block) and RFC 4231 (HMAC tests 2 and 6); `PasswordHash::pbkdf2` matches the published PBKDF2-HMAC-SHA256 vectors for "password" and "salt" (1, 2 and 4096 rounds); `ChaCha20` matches RFC 8439 section 2.4.2; `DataCipher` refuses a flipped byte and a wrong key. |
| Two computers | Run `OOP_Project` and `OOP_Project --data data2`; in one press *Wait for a connection*, in the other connect to `127.0.0.1`. A headless test of the same classes checked hello, delivery, Delivered after ACK, Seen after reading, the offline queue and that nobody can sign in as a remote account. |
| Static checks run in review | C++17 code (`-Wshadow`, zero warnings), no `std::vector` anywhere (`grep`), the layer rule (`grep`), one class per file and file name = class name. |

---

## 11. Viva preparation and a suggested split

The handbook grades individual contribution and questions every line. A split along module lines keeps each person's share coherent:

| Member | Owns | Main files |
|---|---|---|
| 1. Accounts, data and security | A1–A7, R1–R6, Q1, Q3, D1–D3, X1, X5, X6, B6, B7 | core/* (incl. `Array`, `Sha256`, `PasswordHash`, `ChaCha20`, `DataCipher`, `SearchTerm`, `Match`), platform `SecureRandom`/`KeyProtector`, `Account` family, `FollowRequest`, `Group`/`GroupRole`, `RecentSearches`, `UserManager`, `GroupManager`, `SearchEngine`, `FileManager`, `Application` |
| 2. Posts and interaction | P1–P8, C1–C4, I1–I3, I5, I7, F1, F2, F4, X2, X4, X8, B8 | `Post` family, `Comment`, `Likeable`, `SavedCollection`, `Report`, `ReportQueue`, `Filter` family, `Picture`, `Badge` family, `Profile`, `PostManager`, `DeletePostAction`, `FeedOrder` family, `ImageStore`, `TextParser`, `LinkText`, `ui/views/*Card*` |
| 3. Interface, chat and notifications | F3, F6, T1–T4, M1–M3, M6, N1–N3, B2, B9 | `ui/*` (widgets, screens, actions, `UnreadBadge`, `DesktopAlerts`), `Message` family, `Chat`, `Notification` family, `RemoteAccount`, `ChatManager`, `NetworkLink`, `TcpSocket`, `DesktopNotifier`, `NotificationManager`, `ActivityLogger`, `Theme` |

Questions each member should be able to answer:

- Why does `Post` delete its copy constructor? Why does `Picture` define all five special members?
- Where is the type tag turned into a class, and what happens on an unknown tag?
- Walk through what happens, file by file, when someone likes a post.
- Why is navigation deferred in `ScreenManager`? What would break otherwise?
- How does the feed draw six kinds of post without a type check? (The `PostCard` base and the factory.)
- Why are follow lists not in users.dat? (They are relations between records, saved by Id in follows.dat.)
- Where is the one visibility rule, and who calls it?
- How does `Array<T>` hold a `Chip`, which has no default constructor? (Raw memory from `operator new` and placement new; elements are built only when added.) What do its copy constructor and move constructor each do?
- Why is a password stored with a random salt and 20,000 rounds? What happens to an account saved with the old FNV hash?
- Why is the data file's tag checked *before* decrypting, and why are there two keys?
- How does a message reach the other computer without `ChatScreen` knowing about the network? (`MessageSent` → the `NetworkLink` listener.)
- How does the bell learn the unread count without asking every frame? (`UnreadChanged` → `UnreadBadge`.)
