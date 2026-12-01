#pragma once

#include "core/AppError.h"

// Raised when an account asks for something its type or role does not allow.
class PermissionError : public AppError {
public:
    using AppError::AppError;
};
