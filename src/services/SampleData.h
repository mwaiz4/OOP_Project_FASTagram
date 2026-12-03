#pragma once

class ImageStore;
struct AppContext;

// First-run content (section 3.4): sample accounts of every type, the
// practice-partner bot, posts of every kind, comments, chats and groups, so
// every feature can be demonstrated on one computer. The sample photos,
// videos and profile pictures are real files in resources/images; only the
// app icon is drawn in code.
class SampleData {
public:
    SampleData() = delete;

    // Makes the image folders and draws the app icon if it is missing.
    static void ensure_pictures(ImageStore& images);

    // Fills empty data with the sample campus. Returns false if data existed.
    static bool seed_if_empty(AppContext& ctx);

    static constexpr const char* kPassword = "password123";
};
