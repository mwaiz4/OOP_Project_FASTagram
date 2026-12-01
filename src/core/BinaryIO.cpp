#include "core/BinaryIO.h"

#include "core/Serializable.h"

#include <algorithm>
#include <istream>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>

// =====================================================================
// Records: tag, size, bytes
// =====================================================================

void BinaryIO::write_record(std::ostream& out, std::uint8_t tag, const Serializable& record) {
    // The object writes itself into a buffer first, so its size is known.
    std::ostringstream buffer(std::ios::out | std::ios::binary);
    record.write(buffer);
    const std::string bytes = buffer.str();
    if (bytes.size() > kMaxRecordSize) {
        throw std::runtime_error("Record too large to save");
    }
    write_u8(out, tag);
    write_u32(out, static_cast<std::uint32_t>(bytes.size()));
    write_bytes(out, bytes.data(), bytes.size(), "record");
}

std::uint8_t BinaryIO::read_record(std::istream& in, std::string& bytes) {
    const std::uint8_t tag = read_u8(in);
    const std::uint32_t size = read_u32(in);
    if (size > kMaxRecordSize) {
        throw std::runtime_error("Damaged file: record size too large");
    }
    bytes.assign(size, '\0');
    if (size > 0) {
        read_bytes(in, &bytes[0], size, "record");
    }
    return tag;
}

void BinaryIO::read_into(const std::string& bytes, Serializable& record) {
    std::istringstream in(bytes, std::ios::in | std::ios::binary);
    record.read(in);
    // The record size and what the object read must agree exactly.
    if (in.peek() != std::istringstream::traits_type::eof()) {
        throw std::runtime_error("Damaged file: record size does not match its contents");
    }
}

// =====================================================================
// Private low-level helpers
// Every public function below goes through these two, so this is the
// only place that touches the stream directly and checks for errors.
// =====================================================================

void BinaryIO::write_bytes(std::ostream& out, const void* data,
                           std::size_t size, const char* what) {
    // ostream::write copies raw bytes; it needs them seen as chars.
    out.write(reinterpret_cast<const char*>(data),
              static_cast<std::streamsize>(size));

    // Streams don't throw by default; they set a fail flag we must check.
    if (!out) {
        throw std::runtime_error(std::string("Failed to write ") + what);
    }
}

void BinaryIO::read_bytes(std::istream& in, void* data,
                          std::size_t size, const char* what) {
    in.read(reinterpret_cast<char*>(data),
            static_cast<std::streamsize>(size));

    // Fails when the file ends early, i.e. it is truncated or damaged.
    if (!in) {
        throw std::runtime_error(std::string("Failed to read ") + what);
    }
}

// =====================================================================
// File header: "FTG1", version, record count
// =====================================================================

void BinaryIO::write_header(std::ostream& out, std::uint32_t record_count) {
    write_bytes(out, kMagic, sizeof(kMagic), "file header");
    write_u32(out, kVersion);
    write_u32(out, record_count);
}

std::uint32_t BinaryIO::read_header(std::istream& in) {
    char magic[sizeof(kMagic)] = {};
    read_bytes(in, magic, sizeof(magic), "file header");

    if (!std::equal(magic, magic + sizeof(magic), kMagic)) {
        throw std::runtime_error("Not a FASTagram data file");
    }

    const std::uint32_t version = read_u32(in);
    if (version != kVersion) {
        throw std::runtime_error("Unsupported data file version " +
                                 std::to_string(version));
    }

    return read_u32(in);
}

// =====================================================================
// Numbers
// Pattern for every pair: write = write_bytes(&value, sizeof(value), ...)
//                         read  = make a local, read_bytes into it, return it
// =====================================================================

void BinaryIO::write_u8(std::ostream& out, std::uint8_t value) {
    write_bytes(out, &value, sizeof(value), "byte");
}

std::uint8_t BinaryIO::read_u8(std::istream& in) {
    std::uint8_t value = 0;
    read_bytes(in, &value, sizeof(value), "byte");
    return value;
}

void BinaryIO::write_i32(std::ostream& out, std::int32_t value) {
    write_bytes(out, &value, sizeof(value), "integer");
}

std::int32_t BinaryIO::read_i32(std::istream& in) {
    std::int32_t value = 0;
    read_bytes(in, &value, sizeof(value), "integer");
    return value;
}

void BinaryIO::write_u32(std::ostream& out, std::uint32_t value) {
    write_bytes(out, &value, sizeof(value), "count");
}

std::uint32_t BinaryIO::read_u32(std::istream& in) {
    std::uint32_t value = 0;
    read_bytes(in, &value, sizeof(value), "count");
    return value;
}

void BinaryIO::write_i64(std::ostream& out, std::int64_t value) {
    write_bytes(out, &value, sizeof(value), "64-bit integer");
}

std::int64_t BinaryIO::read_i64(std::istream& in) {
    std::int64_t value = 0;
    read_bytes(in, &value, sizeof(value), "64-bit integer");
    return value;
}

// =====================================================================
// Flags
// =====================================================================

void BinaryIO::write_bool(std::ostream& out, bool value) {
    // sizeof(bool) is not fixed by the standard, so store exactly one byte.
    write_u8(out, value ? 1 : 0);
}

bool BinaryIO::read_bool(std::istream& in) {
    const std::uint8_t value = read_u8(in);
    if (value == 0) {
        return false;
    }
    if (value == 1) {
        return true;
    }
    throw std::runtime_error("Damaged file: invalid true/false value");
}

// =====================================================================
// Text
// =====================================================================

void BinaryIO::write_string(std::ostream& out, const std::string& value) {
    if (value.size() > kMaxStringLength) {
        throw std::runtime_error("String too long to save");
    }

    write_u32(out, static_cast<std::uint32_t>(value.size()));
    if (!value.empty()) {
        write_bytes(out, value.data(), value.size(), "text");
    }
}

std::string BinaryIO::read_string(std::istream& in) {
    const std::uint32_t length = read_u32(in);

    // Check before allocating: a damaged length could ask for gigabytes.
    if (length > kMaxStringLength) {
        throw std::runtime_error("Damaged file: text length too large");
    }

    std::string text(length, '\0');
    if (length > 0) {
        read_bytes(in, &text[0], length, "text");
    }
    return text;
}
