#pragma once

#include "core/AppError.h"

// Raised when a data file is missing a part, damaged or cannot be written (D3).
class FileError : public AppError {
public:
    using AppError::AppError;
};
