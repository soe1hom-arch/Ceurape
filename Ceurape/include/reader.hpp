#pragma once

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

class BinaryReader {
public:
    explicit BinaryReader(const std::string& path);
    ~BinaryReader();

    BinaryReader(const BinaryReader&) = delete;
    BinaryReader& operator=(const BinaryReader&) = delete;

    bool is_open() const;
    uint64_t size() const;
    const std::string& path() const;

    bool has_range(uint64_t offset, uint64_t length) const;
    bool read_bytes(uint64_t offset, size_t length, std::vector<uint8_t>& out);

    bool read_u16_le(uint64_t offset, uint16_t& out);
    bool read_u32_le(uint64_t offset, uint32_t& out);
    bool read_u64_le(uint64_t offset, uint64_t& out);

private:
    std::string path_;
    std::ifstream stream_;
    uint64_t file_size_ = 0;
};
