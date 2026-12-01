#pragma once

class ImageStore;
struct AppContext;

// First-run content (section 3.4): sample accounts of every type, the
// practice-partner bot, posts of every kind, comments, chats and groups, so
// every feature can be demonstrated on one computer. All pictures are drawn
// in code and saved as PNG files (section 8), so the project needs no
// downloaded artwork.
class SampleData {
public:
    SampleData() = delete;

    // Draws any missing picture in resources/images (app icon, art, posts, avatars).
    static void ensure_pictures(ImageStore& images);

    // Fills empty data with the sample campus. Returns false if data existed.
    static bool seed_if_empty(AppContext& ctx);

    static constexpr const char* kPassword = "password123";
};
