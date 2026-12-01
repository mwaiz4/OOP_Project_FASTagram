#pragma once

#include "models/Post.h"

// A question with two to four options (P4). The voting rules stay inside the
// poll: one vote per user, so a vote from any screen is a legal vote.
class PollPost : public Post {
public:
    static constexpr std::size_t kMinOptions = 2;
    static constexpr std::size_t kMaxOptions = 4;
    static constexpr std::size_t kMaxOptionText = 60;

    PollPost();
    PollPost(int author_id, const Time& created, const std::string& question,
             const std::vector<std::string>& options, int group_id = 0);

    std::size_t option_count() const;
    const std::string& option(std::size_t index) const;
    int votes_for(std::size_t index) const;
    int total_votes() const;
    bool has_voted(int user_id) const;
    int voted_option(int user_id) const;  // -1 when the user has not voted

    // Returns false if the user already voted. Throws for a bad option.
    bool vote(int user_id, std::size_t index);
    void forget_user(int user_id) override;  // also removes their vote

    PostType type() const override;
    std::string kind_label() const override;
    std::string search_text() const override;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

protected:
    void validate_caption(const std::string& caption) const override;

private:
    struct Option {
        std::string text;
        std::vector<int> voters;
    };

    static std::vector<Option> make_options(const std::vector<std::string>& texts);

    std::vector<Option> options_;
};
