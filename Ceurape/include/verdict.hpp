#pragma once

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

class Report {
public:
    void add(CheckLevel level, const std::string& code, const std::string& message);

    FinalVerdict verdict() const;
    int exit_code() const;
    std::string verdict_label() const;

    void print_text(const std::string& target_path) const;
    void print_json(const std::string& target_path, const std::string& mode) const;

private:
    std::vector<CheckItem> items_;
};
