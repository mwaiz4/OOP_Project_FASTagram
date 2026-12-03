#pragma once

#include "core/Time.h"

#include <iosfwd>
#include <string>

// One report of a post (I5, advanced). A small value class: the report queue
// keeps copies of it, and it writes and reads its own line of reports.txt
// through the stream operators, so the Admin queue is readable as text.
class Report {
public:
    enum class Reason { Spam = 1, Harassment = 2, Inappropriate = 3, Other = 4 };

    Report();
    // A new report with the next Id.
    Report(int post_id, int reporter_id, Reason reason, const Time& created);

    int id() const;
    int post_id() const;
    int reporter_id() const;
    Reason reason() const;
    const Time& created() const;

    static std::string reason_label(Reason reason);  // "Spam", ...
    // The reason named by a label; throws std::invalid_argument when unknown.
    static Reason reason_from(const std::string& label);

    static void set_next_id(int next_id);
    static int peek_next_id();

    // One tab-separated line: id, post, reporter, reason, seconds.
    friend std::ostream& operator<<(std::ostream& out, const Report& report);
    // Reads one such line; sets failbit when it is damaged.
    friend std::istream& operator>>(std::istream& in, Report& report);

private:
    int id_;
    int post_id_;
    int reporter_id_;
    Reason reason_;
    Time created_;

    static int next_id_;
};
