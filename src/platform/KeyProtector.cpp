#include "platform/KeyProtector.h"

#include <stdexcept>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincrypt.h>

namespace {

std::string run(const std::string& input, bool protect) {
    DATA_BLOB in;
    in.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(input.data()));
    in.cbData = static_cast<DWORD>(input.size());
    DATA_BLOB out{0, nullptr};
    const BOOL ok = protect ? CryptProtectData(&in, L"FASTagram data key", nullptr, nullptr, nullptr,
                                               CRYPTPROTECT_UI_FORBIDDEN, &out)
                            : CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN,
                                                 &out);
    if (!ok) {
        throw std::runtime_error(protect ? "Windows could not protect the data key"
                                         : "The data key belongs to another Windows user or computer");
    }
    std::string result(reinterpret_cast<const char*>(out.pbData), out.cbData);
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);  // DPAPI allocated it
    return result;
}

} // namespace

std::string KeyProtector::protect(const std::string& secret) { return run(secret, true); }
std::string KeyProtector::unprotect(const std::string& blob) { return run(blob, false); }

#else

std::string KeyProtector::protect(const std::string& secret) { return secret; }
std::string KeyProtector::unprotect(const std::string& blob) { return blob; }

#endif
