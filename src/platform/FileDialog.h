#pragma once

#include <string>

// The Windows "Open" dialog, for choosing a picture or a video from anywhere
// on the computer. It is modal: the window waits until it closes.
class FileDialog {
public:
    enum class Kind { Picture, Video };

    FileDialog() = delete;

    // The chosen file's full path, or "" when the dialog was cancelled.
    static std::string open(Kind kind);
};
