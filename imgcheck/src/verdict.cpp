#include "verdict.hpp"

#include <iostream>

namespace {
const char* level_str(CheckLevel lv) {
    switch (lv) {
        case CheckLevel::PASS: return "PASS";
        case CheckLevel::WARN: return "WARN";
        case CheckLevel::FAIL: return "FAIL";
    }
    return "UNKNOWN";
}
} // namespace

void Report::add(CheckLevel level, const std::string& code, const std::string& message) {
    items_.push_back(CheckItem{level, code, message});
}

FinalVerdict Report::verdict() const {
    bool has_warn = false;
    for (const auto& item : items_) {
        if (item.level == CheckLevel::FAIL) {
            return FinalVerdict::UNSAFE;
        }
        if (item.level == CheckLevel::WARN) {
            has_warn = true;
        }
    }
    return has_warn ? FinalVerdict::CAUTION : FinalVerdict::SAFE_CANDIDATE;
}

int Report::exit_code() const {
    switch (verdict()) {
        case FinalVerdict::SAFE_CANDIDATE: return 0;
        case FinalVerdict::CAUTION:        return 1;
        case FinalVerdict::UNSAFE:         return 2;
    }
    return 2;
}

std::string Report::verdict_label() const {
    switch (verdict()) {
        case FinalVerdict::SAFE_CANDIDATE: return "SAFE_CANDIDATE";
        case FinalVerdict::CAUTION:        return "CAUTION";
        case FinalVerdict::UNSAFE:         return "UNSAFE";
    }
    return "UNSAFE";
}

void Report::print_text(const std::string& target_path) const {
    std::cout << "Target  : " << target_path << "\n";
    std::cout << "Verdict : " << verdict_label() << "\n";
    std::cout << "Checks  :\n";
    for (const auto& item : items_) {
        std::cout << "  [" << level_str(item.level) << "] "
                  << item.code << " - " << item.message << "\n";
    }
}
