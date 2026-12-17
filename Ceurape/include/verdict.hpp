#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum class CheckLevel {
    PASS,
    WARN,
    FAIL
};

enum class FinalVerdict {
    SAFE_CANDIDATE,
    CAUTION,
    UNSAFE
};

struct CheckItem {
    CheckLevel level;
    std::string code;
    std::string message;
};

struct ReportMeta {
    uint64_t file_size = 0;
    uint64_t max_size = 0;
    uint64_t logical_size = 0;
    uint64_t parsed_end = 0;
    std::string detected_type;
};

class Report {
public:
    void add(CheckLevel level, const std::string& code, const std::string& message);
    void set_meta(const ReportMeta& meta);
    const ReportMeta& meta() const;

    FinalVerdict verdict() const;
    int exit_code() const;
    std::string verdict_label() const;

    void print_text(const std::string& target_path) const;
    void print_json(const std::string& target_path, const std::string& mode) const;

private:
    std::vector<CheckItem> items_;
    ReportMeta meta_;
};
