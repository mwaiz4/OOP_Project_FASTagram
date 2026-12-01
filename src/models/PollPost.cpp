#include "models/PollPost.h"

#include "core/BinaryIO.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

#include <algorithm>
#include <stdexcept>

PollPost::PollPost() = default;

PollPost::PollPost(int author_id, const Time& created, const std::string& question,
                   const std::vector<std::string>& options, int group_id)
    : Post(author_id, created, question, group_id), options_(make_options(options)) {
    validate_caption(caption());
}

std::vector<PollPost::Option> PollPost::make_options(const std::vector<std::string>& texts) {
    std::vector<Option> result;
    for (const std::string& raw : texts) {
        const std::string text = TextParser::trim(raw);
        if (text.empty()) {
            continue;  // blank boxes on the form are ignored
        }
        if (text.size() > kMaxOptionText) {
            throw ValidationError("A poll option can be at most 60 characters");
        }
        for (const Option& existing : result) {
            if (TextParser::lower(existing.text) == TextParser::lower(text)) {
                throw ValidationError("Poll options must be different");
            }
        }
        result.push_back(Option{text, {}});
    }
    if (result.size() < kMinOptions || result.size() > kMaxOptions) {
        throw ValidationError("A poll needs 2 to 4 options");
    }
    return result;
}

void PollPost::validate_caption(const std::string& caption) const {
    if (caption.empty()) {
        throw ValidationError("A poll needs a question");
    }
    Post::validate_caption(caption);
}

std::size_t PollPost::option_count() const { return options_.size(); }

const std::string& PollPost::option(std::size_t index) const {
    if (index >= options_.size()) {
        throw std::out_of_range("Poll has no such option");
    }
    return options_[index].text;
}

int PollPost::votes_for(std::size_t index) const {
    if (index >= options_.size()) {
        throw std::out_of_range("Poll has no such option");
    }
    return static_cast<int>(options_[index].voters.size());
}

int PollPost::total_votes() const {
    int total = 0;
    for (const Option& option : options_) {
        total += static_cast<int>(option.voters.size());
    }
    return total;
}

int PollPost::voted_option(int user_id) const {
    for (std::size_t i = 0; i < options_.size(); ++i) {
        const std::vector<int>& voters = options_[i].voters;
        if (std::find(voters.begin(), voters.end(), user_id) != voters.end()) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

bool PollPost::has_voted(int user_id) const { return voted_option(user_id) >= 0; }

bool PollPost::vote(int user_id, std::size_t index) {
    if (user_id <= 0) {
        throw std::invalid_argument("User ID must be positive");
    }
    if (index >= options_.size()) {
        throw std::out_of_range("Poll has no such option");
    }
    if (has_voted(user_id)) {
        return false;
    }
    options_[index].voters.push_back(user_id);
    return true;
}

void PollPost::forget_user(int user_id) {
    Post::forget_user(user_id);
    for (Option& option : options_) {
        option.voters.erase(std::remove(option.voters.begin(), option.voters.end(), user_id),
                            option.voters.end());
    }
}

PostType PollPost::type() const { return PostType::Poll; }
std::string PollPost::kind_label() const { return "Poll"; }

std::string PollPost::search_text() const {
    std::string text = caption();
    for (const Option& option : options_) {
        text += ' ' + option.text;
    }
    return text;
}

void PollPost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::write_u32(out, static_cast<std::uint32_t>(options_.size()));
    for (const Option& option : options_) {
        BinaryIO::write_string(out, option.text);
        BinaryIO::write_u32(out, static_cast<std::uint32_t>(option.voters.size()));
        for (int voter : option.voters) {
            BinaryIO::write_i32(out, voter);
        }
    }
}

void PollPost::read(std::istream& in) {
    Post::read(in);
    const std::uint32_t count = BinaryIO::read_u32(in);
    if (count < kMinOptions || count > kMaxOptions) {
        throw std::runtime_error("Damaged poll record");
    }
    std::vector<Option> options;
    for (std::uint32_t i = 0; i < count; ++i) {
        Option option;
        option.text = BinaryIO::read_string(in);
        const std::uint32_t voters = BinaryIO::read_u32(in);
        if (voters > 1000000) {
            throw std::runtime_error("Damaged poll record");
        }
        for (std::uint32_t v = 0; v < voters; ++v) {
            option.voters.push_back(BinaryIO::read_i32(in));
        }
        options.push_back(option);
    }
    options_ = options;
}
