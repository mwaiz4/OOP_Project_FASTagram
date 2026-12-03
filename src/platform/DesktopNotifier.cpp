#include "platform/DesktopNotifier.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>

#include <cwchar>

namespace {

constexpr UINT kIconId = 1;

std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return std::wstring();
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &wide[0], length);
    return wide;
}

void copy_into(wchar_t* target, std::size_t capacity, const std::string& text) {
    const std::wstring wide = widen(text);
    std::wcsncpy(target, wide.c_str(), capacity - 1);
    target[capacity - 1] = L'\0';
}

NOTIFYICONDATAW base_data(void* window) {
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = static_cast<HWND>(window);
    data.uID = kIconId;
    return data;
}

} // namespace

DesktopNotifier::DesktopNotifier(void* window_handle) : window_(window_handle), icon_added_(false) {
    if (window_ == nullptr) {
        return;
    }
    NOTIFYICONDATAW data = base_data(window_);
    data.uFlags = NIF_ICON | NIF_TIP;
    // The program's own icon (application.rc); Windows' default otherwise.
    data.hIcon = LoadIconW(GetModuleHandleW(nullptr), L"GLFW_ICON");
    if (data.hIcon == nullptr) {
        data.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));  // IDI_APPLICATION
    }
    copy_into(data.szTip, sizeof(data.szTip) / sizeof(data.szTip[0]), "FASTagram");
    icon_added_ = Shell_NotifyIconW(NIM_ADD, &data) != FALSE;
}

DesktopNotifier::~DesktopNotifier() {
    if (icon_added_) {
        NOTIFYICONDATAW data = base_data(window_);
        Shell_NotifyIconW(NIM_DELETE, &data);
    }
}

bool DesktopNotifier::available() const { return icon_added_; }

bool DesktopNotifier::show(const std::string& title, const std::string& message) {
    if (!icon_added_) {
        return false;
    }
    NOTIFYICONDATAW data = base_data(window_);
    data.uFlags = NIF_INFO;
    data.dwInfoFlags = NIIF_INFO;
    copy_into(data.szInfoTitle, sizeof(data.szInfoTitle) / sizeof(data.szInfoTitle[0]), title);
    copy_into(data.szInfo, sizeof(data.szInfo) / sizeof(data.szInfo[0]), message);
    return Shell_NotifyIconW(NIM_MODIFY, &data) != FALSE;
}

#else

DesktopNotifier::DesktopNotifier(void* window_handle) : window_(window_handle), icon_added_(false) {}
DesktopNotifier::~DesktopNotifier() = default;
bool DesktopNotifier::available() const { return false; }
bool DesktopNotifier::show(const std::string&, const std::string&) { return false; }

#endif
