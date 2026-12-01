#pragma once

#include <string>

// An action that can be taken back for a short time (I7). Deleting is not a
// bare erasure: the action knows how to undo itself, and commits for good
// when its time runs out.
class UndoableAction {
public:
    explicit UndoableAction(float seconds) : remaining_(seconds) {}
    virtual ~UndoableAction() = default;

    UndoableAction(const UndoableAction&) = delete;
    UndoableAction& operator=(const UndoableAction&) = delete;

    virtual void undo() = 0;
    virtual void commit() = 0;
    virtual std::string description() const = 0;

    // Counts down; returns true once the time has run out.
    bool tick(float seconds) {
        remaining_ -= seconds;
        return remaining_ <= 0.0f;
    }
    float remaining() const { return remaining_; }

private:
    float remaining_;
};
