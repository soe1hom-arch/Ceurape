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

std::string json_escape(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (unsigned char c : input) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    return out;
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

void Report::print_json(const std::string& target_path, const std::string& mode) const {
    std::cout << "{\n";
    std::cout << "  \"target\": \"" << json_escape(target_path) << "\",\n";
    std::cout << "  \"mode\": \"" << json_escape(mode) << "\",\n";
    std::cout << "  \"verdict\": \"" << json_escape(verdict_label()) << "\",\n";
    std::cout << "  \"exit_code\": " << exit_code() << ",\n";
    std::cout << "  \"checks\": [\n";
    for (size_t i = 0; i < items_.size(); ++i) {
        const auto& item = items_[i];
        std::cout << "    {\n";
        std::cout << "      \"level\": \"" << level_str(item.level) << "\",\n";
        std::cout << "      \"code\": \"" << json_escape(item.code) << "\",\n";
        std::cout << "      \"message\": \"" << json_escape(item.message) << "\"\n";
        std::cout << "    }" << (i + 1 < items_.size() ? "," : "") << "\n";
    }
    std::cout << "  ]\n";
    std::cout << "}\n";
}
