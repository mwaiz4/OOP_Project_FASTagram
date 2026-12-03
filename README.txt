FASTagram - OOP semester project
================================
A desktop photo-sharing app for campus life, written in C++17 with raylib.
See CODEBASE.md for a full guide to the code.

Building
--------
Visual Studio 2022: run build-VisualStudio2022.bat, open the generated .sln,
                    build, and run OOP_Project.
Visual Studio 2026: run build-VisualStudio2026.bat and open OOP_Project.slnx.
MinGW-w64:          run build-MinGW-W64.bat, then mingw32-make config=debug_x64

The first premake run downloads raylib into build/external. Run premake again
after adding a .cpp file.

Running
-------
The program finds the project folder by itself, so it can be started from the
project root or from bin/Debug. On the first run it draws its sample pictures
and creates a sample campus. Sample accounts: ayesha, hamza.k, sara, bilal,
drkhan, robotics, admin - password: password123 (admin also sees
Settings > Reported posts). Delete the data folder to start again.

To try messages between two computers on one machine, start a second copy
with its own data folder:  OOP_Project --data data2
Then in one copy choose Settings > Connect computers > Wait for a connection,
and in the other connect to 127.0.0.1. On two computers, connect to the
address the waiting computer shows. Allow FASTagram through the Windows
firewall when asked (private networks).

Keyboard: Esc back, Ctrl+N new post, F11 full screen, F1 layout overlay

Folder map (src/)
-----------------
app       Application and main.cpp
ui        widgets, views (how models are drawn), actions, screens,
          DesktopAlerts
services  managers: users, posts, chats, notifications, search, groups,
          reports, network link, images, files, sample data
models    data classes: Account, Post, Comment, Message, Notification, Group,
          Badge and Filter families, SavedCollection, Report, RecentSearches
core      Array (the program's one list), Time, RollNumber, Serializable,
          BinaryIO, Session, Theme, Config, Picture, TextParser, SearchTerm,
          Match, Sha256, PasswordHash, ChaCha20, DataCipher, events and
          exceptions
platform  operating-system wrappers: TcpSocket, SecureRandom, KeyProtector,
          DesktopNotifier (the only files that include windows.h)

A layer includes only the layers below it. docs/ClassDiagram.svg is the
one-page class diagram of the main families.

Where drawing code lives
------------------------
We use the view-class design: model classes hold data only and never include
raylib or ui headers. Each kind of post is drawn by a matching view class in
src/ui/views (PhotoPostCard for PhotoPost, TextPostCard for TextPost, ...),
built from the post and reading its data through const methods. Chat messages
are drawn the same way by MessageBubble classes.

Features
--------
All 54 Core features of the handbook.
Advanced: P8 Save and collect, Q3 Recent searches, F6 Unread badge,
          I5 Report.
Bonus:    B2 Messages between two computers, B6 Strong password hashing,
          B7 Encrypted data files, B8 Rich text with inline links
          (**bold**, *italic*, [label](link)), B9 Operating-system
          notifications.
Other optional elements (stories, events, calm mode, ...) are left out, as
section 2 allows. CODEBASE.md maps every feature to its code.

Lists
-----
The program does not use std::vector. Every list is an Array<T>
(src/core/Array.h), our own class that manages its dynamically allocated
memory itself.

External libraries
------------------
raylib (master branch, downloaded by premake) - zlib/libpng licence.
No other libraries. SHA-256, HMAC, PBKDF2 and ChaCha20 are written in
src/core. The bonus items use only Windows' own system libraries:
bcrypt (random numbers), crypt32 (DPAPI key protection), ws2_32 (sockets)
and shell32 (notification-area icon).

Data folder
-----------
The .dat files are encrypted with a key in data/data.key that Windows ties
to the current Windows user, so hand in the project without the data
folder; a fresh sample campus is created on the first run.
