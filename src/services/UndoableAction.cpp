#include "services/UndoableAction.h"

UndoableAction::UndoableAction(float seconds)
    : remaining_(seconds) {}

UndoableAction::~UndoableAction() = default;

bool UndoableAction::tick(float seconds) {
    remaining_ -= seconds;
    return remaining_ <= 0.0f;
}

float UndoableAction::remaining() const { return remaining_; }
