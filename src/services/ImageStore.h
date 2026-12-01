#pragma once

#include "raylib.h"

#include <map>
#include <string>
#include <vector>

class Picture;

// The one store that owns every image of the program (C2). Images are named
// relative to resources/images, e.g. "posts/p_12.png", "art/campus_1.png",
// "avatars/avatar_3.png" or "chat/c_5.png". Textures are loaded on first use
// and cached; the cache owns them and unloads them in the destructor, so no
// pixel buffer is ever duplicated on the GPU.
class ImageStore {
public:
    explicit ImageStore(const std::string& root = "resources/images");
    ~ImageStore();

    ImageStore(const ImageStore&) = delete;
    ImageStore& operator=(const ImageStore&) = delete;

    const std::string& root() const;
    std::string path_of(const std::string& name) const;
    bool exists(const std::string& name) const;
    void ensure_folders() const;

    // The cached texture, or nullptr when the file is missing. Needs a window.
    // The pointer stays valid until delete_file() or unload_all().
    const Texture2D* texture(const std::string& name);

    // Reads any picture file (e.g. one dropped on the window). Throws FileError.
    Picture load_picture(const std::string& file_path) const;
    // Saves a picture as PNG in a folder and returns its name. The stem is made
    // unique if a file with that name already exists.
    std::string save_picture(const Picture& picture, const std::string& folder,
                             const std::string& stem);

    std::vector<std::string> list(const std::string& folder) const;  // sorted names
    // Removes a post or chat picture from disk and from the cache.
    void delete_file(const std::string& name);
    void unload_all();

private:
    std::string root_;
    std::map<std::string, Texture2D> textures_;  // owned GPU textures
};
