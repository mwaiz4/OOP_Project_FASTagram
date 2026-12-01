#pragma once

#include "core/AppError.h"

// Raised when input would leave an object in an invalid state
// (empty username, short password, caption too long, ...).
class ValidationError : public AppError {
public:
    using AppError::AppError;
};
