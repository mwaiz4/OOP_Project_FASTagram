#include "models/LostFoundPost.h"

#include "core/BinaryIO.h"
#include "core/PermissionError.h"
#include "core/TextParser.h"
#include "core/ValidationError.h"

#include <stdexcept>

LostFoundPost::LostFoundPost()
    : found_(false), status_(Status::Open) {}

LostFoundPost::LostFoundPost(int author_id, const Time& created, const std::string& item,
                             const std::string& place, bool found, const std::string& details)
    : Post(author_id, created, details),
      item_(checked(item, "item")),
      place_(checked(place, "place")),
      found_(found),
      status_(Status::Open) {
    validate_caption(caption());
}

std::string LostFoundPost::checked(const std::string& value, const char* what) {
    const std::string clean = TextParser::trim(value);
    if (clean.empty() || clean.size() > kMaxField) {
        throw ValidationError(std::string("The ") + what + " must be 1 to 60 characters");
    }
    return clean;
}

const std::string& LostFoundPost::item() const { return item_; }
const std::string& LostFoundPost::place() const { return place_; }
bool LostFoundPost::is_found_item() const { return found_; }
LostFoundPost::Status LostFoundPost::status() const { return status_; }
bool LostFoundPost::is_open() const { return status_ == Status::Open; }

void LostFoundPost::claim(int requester_id) {
    if (requester_id != author_id()) {
        throw PermissionError("Only the person who posted the item can mark it claimed");
    }
    if (status_ != Status::Open) {
        throw ValidationError("This item is already claimed");
    }
    status_ = Status::Claimed;
}

PostType LostFoundPost::type() const { return PostType::LostFound; }
std::string LostFoundPost::kind_label() const { return found_ ? "Found" : "Lost"; }

std::string LostFoundPost::search_text() const {
    return item_ + ' ' + place_ + ' ' + caption();
}

void LostFoundPost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::write_string(out, item_);
    BinaryIO::write_string(out, place_);
    BinaryIO::write_bool(out, found_);
    BinaryIO::write_u8(out, static_cast<std::uint8_t>(status_));
}

void LostFoundPost::read(std::istream& in) {
    Post::read(in);
    item_ = checked(BinaryIO::read_string(in), "item");
    place_ = checked(BinaryIO::read_string(in), "place");
    found_ = BinaryIO::read_bool(in);
    const std::uint8_t status = BinaryIO::read_u8(in);
    if (status != 1 && status != 2) {
        throw std::runtime_error("Damaged lost-and-found record");
    }
    status_ = static_cast<Status>(status);
}
