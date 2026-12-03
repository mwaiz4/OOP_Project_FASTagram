#include "services/ImageStore.h"
#include "core/Array.h"

#include "core/FileError.h"
#include "core/Picture.h"
#include "core/TextParser.h"

#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

namespace {

bool is_picture_file(const fs::path& path) {
    const std::string ext = TextParser::lower(path.extension().string());
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp";
}

const char* const kVideoTypes[] = {".mp4", ".mov", ".m4v", ".wmv", ".avi"};

} // namespace

ImageStore::ImageStore(const std::string& root)
    : root_(root) {}

ImageStore::~ImageStore() {
    unload_all();
}

const std::string& ImageStore::root() const { return root_; }

std::string ImageStore::path_of(const std::string& name) const {
    return (fs::path(root_) / name).string();
}

bool ImageStore::exists(const std::string& name) const {
    std::error_code error;
    return !name.empty() && fs::is_regular_file(path_of(name), error);
}

void ImageStore::ensure_folders() const {
    std::error_code error;
    for (const char* folder : {"posts", "art", "avatars", "chat"}) {
        fs::create_directories(fs::path(root_) / folder, error);
    }
}

const Texture2D* ImageStore::texture(const std::string& name) {
    const auto found = textures_.find(name);
    if (found != textures_.end()) {
        return &found->second;
    }
    if (!exists(name)) {
        return nullptr;
    }
    Texture2D loaded = LoadTexture(path_of(name).c_str());
    if (loaded.id == 0) {
        return nullptr;
    }
    // Mipmaps keep large pictures smooth when they are drawn small.
    GenTextureMipmaps(&loaded);
    SetTextureFilter(loaded, TEXTURE_FILTER_TRILINEAR);
    return &textures_.emplace(name, loaded).first->second;
}

Picture ImageStore::load_picture(const std::string& file_path) const {
    if (!is_picture_file(fs::path(file_path))) {
        throw FileError("Only PNG, JPG and BMP pictures can be used");
    }
    Image image = LoadImage(file_path.c_str());
    if (image.data == nullptr || image.width <= 0 || image.height <= 0) {
        throw FileError("Could not read the picture " + fs::path(file_path).filename().string());
    }
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Picture picture(image.width, image.height, static_cast<const unsigned char*>(image.data));
    UnloadImage(image);
    return picture;
}

std::string ImageStore::save_picture(const Picture& picture, const std::string& folder,
                                     const std::string& stem) {
    if (picture.empty()) {
        throw FileError("There is no picture to save");
    }
    ensure_folders();
    std::string name = folder + "/" + stem + ".png";
    for (int n = 2; exists(name); ++n) {
        name = folder + "/" + stem + "_" + std::to_string(n) + ".png";
    }
    Image image{};
    image.data = const_cast<unsigned char*>(picture.data());  // ExportImage only reads it
    image.width = picture.width();
    image.height = picture.height();
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    if (!ExportImage(image, path_of(name).c_str())) {
        throw FileError("Could not save the picture");
    }
    return name;
}

bool ImageStore::is_video_file(const std::string& file_path) {
    const std::string ext = TextParser::lower(fs::path(file_path).extension().string());
    for (const char* type : kVideoTypes) {
        if (ext == type) {
            return true;
        }
    }
    return false;
}

std::string ImageStore::copy_video(const std::string& file_path, const std::string& folder,
                                   const std::string& stem) {
    if (!is_video_file(file_path)) {
        throw FileError("Only MP4, MOV, M4V, WMV and AVI videos can be used");
    }
    std::error_code error;
    const std::uintmax_t bytes = fs::file_size(file_path, error);
    if (error) {
        throw FileError("Could not read the video " + fs::path(file_path).filename().string());
    }
    if (bytes > kMaxVideoBytes) {
        throw FileError("Videos can be at most 300 MB");
    }
    ensure_folders();
    const std::string ext = TextParser::lower(fs::path(file_path).extension().string());
    std::string name = folder + "/" + stem + ext;
    for (int n = 2; exists(name); ++n) {
        name = folder + "/" + stem + "_" + std::to_string(n) + ext;
    }
    if (!fs::copy_file(file_path, path_of(name), error) || error) {
        throw FileError("Could not copy the video into the app's folder");
    }
    return name;
}

Array<std::string> ImageStore::list(const std::string& folder) const {
    Array<std::string> names;
    std::error_code error;
    const fs::path dir = fs::path(root_) / folder;
    if (!fs::is_directory(dir, error)) {
        return names;
    }
    for (const auto& entry : fs::directory_iterator(dir, error)) {
        if (entry.is_regular_file() && is_picture_file(entry.path())) {
            names.push_back(folder + "/" + entry.path().filename().string());
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

void ImageStore::delete_file(const std::string& name) {
    // Only pictures the program made itself may be deleted.
    if (name.rfind("posts/", 0) != 0 && name.rfind("chat/", 0) != 0) {
        return;
    }
    // The shipped sample media stay even when a sample post is deleted, so a
    // fresh data folder can always be seeded again.
    if (name.rfind("posts/sample_", 0) == 0) {
        return;
    }
    const auto found = textures_.find(name);
    if (found != textures_.end()) {
        UnloadTexture(found->second);
        textures_.erase(found);
    }
    std::error_code error;
    fs::remove(path_of(name), error);
}

void ImageStore::unload_all() {
    for (auto& entry : textures_) {
        UnloadTexture(entry.second);
    }
    textures_.clear();
}
