#pragma once

#include <stdexcept>

// Base of every error FASTagram raises on purpose. Screens and the startup
// code catch AppError in one place and show its message to the user.
class AppError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
