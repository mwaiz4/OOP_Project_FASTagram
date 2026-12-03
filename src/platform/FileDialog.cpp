#include "platform/FileDialog.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commdlg.h>

std::string FileDialog::open(Kind kind) {
    wchar_t path[MAX_PATH * 4] = L"";
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = GetActiveWindow();
    // Each filter is a label and a pattern, separated and ended by '\0'.
    dialog.lpstrFilter = kind == Kind::Picture
                             ? L"Pictures (PNG, JPG, BMP)\0*.png;*.jpg;*.jpeg;*.bmp\0"
                             : L"Videos (MP4, MOV, M4V, WMV, AVI)\0*.mp4;*.mov;*.m4v;*.wmv;*.avi\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = static_cast<DWORD>(sizeof(path) / sizeof(path[0]));
    dialog.lpstrTitle = kind == Kind::Picture ? L"Choose a picture" : L"Choose a video";
    // NOCHANGEDIR keeps the program's working folder, where data/ lives.
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!GetOpenFileNameW(&dialog)) {
        return std::string();
    }
    const int length = WideCharToMultiByte(CP_UTF8, 0, path, -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(length > 0 ? length - 1 : 0), '\0');
    if (length > 1) {
        WideCharToMultiByte(CP_UTF8, 0, path, -1, &result[0], length, nullptr, nullptr);
    }
    return result;
}

#else

std::string FileDialog::open(Kind) { return std::string(); }

#endif
