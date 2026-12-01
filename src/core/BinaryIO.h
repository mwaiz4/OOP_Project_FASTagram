#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>

class Serializable;

// Helpers for the binary .dat files (section 5). Every model class uses these
// in its write()/read() so the file format is written in exactly one place.
//
// Rules followed by every function:
//  - A std::string is never written in one call: length first, then characters.
//  - Every read checks the stream and throws std::runtime_error on failure,
//    so a short or damaged file is reported instead of loading garbage.
class BinaryIO {
public:
    // Only static functions, so no BinaryIO object is ever created.
    BinaryIO() = delete;

    // ----- Whole-file header: "FTG1", version, record count -----

    static constexpr char kMagic[4] = {'F', 'T', 'G', '1'};
    static constexpr std::uint32_t kVersion = 1;

    static void write_header(std::ostream& out, std::uint32_t record_count);
    // Checks the magic text and version; returns the record count.
    static std::uint32_t read_header(std::istream& in);

    // ----- Numbers -----

    static void write_u8(std::ostream& out, std::uint8_t value);
    static std::uint8_t read_u8(std::istream& in);

    static void write_i32(std::ostream& out, std::int32_t value);
    static std::int32_t read_i32(std::istream& in);

    static void write_u32(std::ostream& out, std::uint32_t value);
    static std::uint32_t read_u32(std::istream& in);

    static void write_i64(std::ostream& out, std::int64_t value);
    static std::int64_t read_i64(std::istream& in);

    // ----- Flags -----

    // Stored as one byte: 0 or 1. Any other byte is treated as damage.
    static void write_bool(std::ostream& out, bool value);
    static bool read_bool(std::istream& in);

    // ----- Text -----

    // Length (u32) followed by the characters.
    static void write_string(std::ostream& out, const std::string& value);
    // Rejects lengths above kMaxStringLength before allocating anything.
    static std::string read_string(std::istream& in);

    // Upper limit for one saved string (1 MB). Protects against a damaged
    // length field asking for gigabytes of memory.
    static constexpr std::uint32_t kMaxStringLength = 1024 * 1024;

    // ----- Records (section 5) -----
    // A record is: one-byte type tag, the record size (u32), then the bytes the
    // object writes about itself. The size lets a damaged record be detected
    // even when every field inside it happens to parse.

    static void write_record(std::ostream& out, std::uint8_t tag, const Serializable& record);
    // Reads the tag and the record's bytes. The caller makes the right object
    // from the tag (a factory) and then calls read_into().
    static std::uint8_t read_record(std::istream& in, std::string& bytes);
    // The object reads itself from the bytes, which must be used up exactly.
    static void read_into(const std::string& bytes, Serializable& record);

    static constexpr std::uint32_t kMaxRecordSize = 64u * 1024u * 1024u;

private:
    // Shared low-level helpers used by every public function above.
    static void write_bytes(std::ostream& out, const void* data,
                            std::size_t size, const char* what);
    static void read_bytes(std::istream& in, void* data,
                           std::size_t size, const char* what);
};
