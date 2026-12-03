#include "models/Report.h"

#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>

int Report::next_id_ = 1;

Report::Report() : id_(0), post_id_(0), reporter_id_(0), reason_(Reason::Other), created_(0) {}

Report::Report(int post_id, int reporter_id, Reason reason, const Time& created)
    : id_(next_id_++), post_id_(post_id), reporter_id_(reporter_id), reason_(reason), created_(created) {}

int Report::id() const { return id_; }
int Report::post_id() const { return post_id_; }
int Report::reporter_id() const { return reporter_id_; }
Report::Reason Report::reason() const { return reason_; }
const Time& Report::created() const { return created_; }

std::string Report::reason_label(Reason reason) {
    switch (reason) {
    case Reason::Spam: return "Spam";
    case Reason::Harassment: return "Harassment";
    case Reason::Inappropriate: return "Inappropriate";
    case Reason::Other: return "Other";
    }
    return "Other";
}

Report::Reason Report::reason_from(const std::string& label) {
    for (Reason reason : {Reason::Spam, Reason::Harassment, Reason::Inappropriate, Reason::Other}) {
        if (reason_label(reason) == label) {
            return reason;
        }
    }
    throw std::invalid_argument("unknown report reason: " + label);
}

void Report::set_next_id(int next_id) { next_id_ = next_id; }
int Report::peek_next_id() { return next_id_; }

std::ostream& operator<<(std::ostream& out, const Report& report) {
    out << report.id_ << '\t' << report.post_id_ << '\t' << report.reporter_id_ << '\t'
        << Report::reason_label(report.reason_) << '\t' << report.created_.seconds();
    return out;
}

std::istream& operator>>(std::istream& in, Report& report) {
    std::string line;
    if (!std::getline(in, line)) {
        return in;
    }
    std::istringstream fields(line);
    int id = 0;
    int post_id = 0;
    int reporter_id = 0;
    std::string reason;
    Time::seconds_type seconds = 0;
    if (!(fields >> id >> post_id >> reporter_id >> reason >> seconds) || id <= 0 || post_id <= 0 ||
        reporter_id <= 0 || seconds < 0) {
        in.setstate(std::ios::failbit);
        return in;
    }
    try {
        report.reason_ = Report::reason_from(reason);
    } catch (const std::invalid_argument&) {
        in.setstate(std::ios::failbit);
        return in;
    }
    report.id_ = id;
    report.post_id_ = post_id;
    report.reporter_id_ = reporter_id;
    report.created_ = Time(seconds);
    return in;
}
