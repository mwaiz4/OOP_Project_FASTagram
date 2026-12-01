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
after adding a .cpp file. The solution also contains FASTagramTests, the
automated tests (core, models and services, no window needed).

Running
-------
The program finds the project folder by itself, so it can be started from the
project root or from bin/Debug. On the first run it draws its sample pictures
and creates a sample campus. Sample accounts: ayesha, hamza.k, sara, bilal,
drkhan, robotics, admin - password: password123. Delete the data folder to
start again.

Options:  --data <folder>         use another data folder
          --screenshots <folder>  save a picture of every screen and exit
Keyboard: Esc back, Ctrl+N new post, F11 full screen, F1 layout overlay

Layers (src/)
-------------
app       Application and main.cpp
ui        widgets, views (how models are drawn), actions, screens
services  managers: users, posts, chats, notifications, search, groups,
          images, files, sample data
models    data classes: Account, Post, Comment, Message, Notification, Group,
          Badge and Filter families
core      Time, RollNumber, Serializable, BinaryIO, Session, Theme, Config,
          Picture, TextParser, events and exceptions

A layer includes only the layers below it.

Where drawing code lives
------------------------
We use the view-class design: model classes hold data only and never include
raylib or ui headers. Each kind of post is drawn by a matching view class in
src/ui/views (PhotoPostCard for PhotoPost, TextPostCard for TextPost, ...),
built from the post and reading its data through const methods. Chat messages
are drawn the same way by MessageBubble classes.

Features
--------
All 54 Core features of the handbook. No optional (Advanced) features and no
bonus items. Their screen elements (stories, events, calm mode, ...) are left
out, as section 2 allows.

External libraries
------------------
raylib (master branch, downloaded by premake) - zlib/libpng licence.
No other libraries.
