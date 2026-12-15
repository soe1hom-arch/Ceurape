#include "reader.hpp"

#include <limits>

BinaryReader::BinaryReader(const std::string& path)
    : path_(path), stream_(path, std::ios::binary | std::ios::ate) {
    if (stream_.is_open()) {
        std::streampos end_pos = stream_.tellg();
        if (end_pos > 0) {
            file_size_ = static_cast<uint64_t>(end_pos);
        }
        stream_.clear();
        stream_.seekg(0, std::ios::beg);
    }
}

BinaryReader::~BinaryReader() {
    if (stream_.is_open()) {
        stream_.close();
    }
}

bool BinaryReader::is_open() const {
    return stream_.is_open();
}

uint64_t BinaryReader::size() const {
    return file_size_;
}

const std::string& BinaryReader::path() const {
    return path_;
}

bool BinaryReader::has_range(uint64_t offset, uint64_t length) const {
    if (!is_open()) return false;
    if (length > std::numeric_limits<uint64_t>::max() - offset) return false;
    return (offset + length) <= file_size_;
}

bool BinaryReader::read_bytes(uint64_t offset, size_t length, std::vector<uint8_t>& out) {
    out.clear();
    if (!has_range(offset, static_cast<uint64_t>(length))) {
        return false;
    }

    out.resize(length);
    if (length == 0) return true;

    stream_.clear();
    stream_.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    if (!stream_.good()) return false;

    stream_.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(length));
    return stream_.gcount() == static_cast<std::streamsize>(length);
}

bool BinaryReader::read_u16_le(uint64_t offset, uint16_t& out) {
    std::vector<uint8_t> buf;
    if (!read_bytes(offset, 2, buf)) return false;
    out = static_cast<uint16_t>(buf[0]) |
          (static_cast<uint16_t>(buf[1]) << 8);
    return true;
}

bool BinaryReader::read_u32_le(uint64_t offset, uint32_t& out) {
    std::vector<uint8_t> buf;
    if (!read_bytes(offset, 4, buf)) return false;
    out = static_cast<uint32_t>(buf[0]) |
          (static_cast<uint32_t>(buf[1]) << 8) |
          (static_cast<uint32_t>(buf[2]) << 16) |
          (static_cast<uint32_t>(buf[3]) << 24);
    return true;
}

bool BinaryReader::read_u64_le(uint64_t offset, uint64_t& out) {
    std::vector<uint8_t> buf;
    if (!read_bytes(offset, 8, buf)) return false;
    out = 0;
    for (size_t i = 0; i < 8; ++i) {
        out |= (static_cast<uint64_t>(buf[i]) << (i * 8));
    }
    return true;
}
