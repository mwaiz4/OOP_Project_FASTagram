#pragma once

#include "core/EventListener.h"

class FileManager;
class UserManager;

// Appends one line to activity.log for every important action (N3). It is a
// listener: it hears about events from the EventBus, and no screen ever
// tells it what to write.
class ActivityLogger : public EventListener {
public:
    ActivityLogger(const FileManager& files, const UserManager& users);

    void on_event(const AppEvent& event) override;
    int lines_written() const;

private:
    const FileManager& files_;
    const UserManager& users_;
    int lines_written_;
};
