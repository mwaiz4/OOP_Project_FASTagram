#include "platform/SecureRandom.h"

#include <stdexcept>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>

std::string SecureRandom::bytes(std::size_t count) {
    std::string result(count, '\0');
    if (count == 0) {
        return result;
    }
    const NTSTATUS status = BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(&result[0]),
                                            static_cast<ULONG>(count), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (status < 0) {
        throw std::runtime_error("The system random generator failed");
    }
    return result;
}

#else
#include <random>

std::string SecureRandom::bytes(std::size_t count) {
    std::random_device device;  // /dev/urandom on Linux and macOS
    std::string result;
    result.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        result += static_cast<char>(device() & 0xFF);
    }
    return result;
}
#endif
