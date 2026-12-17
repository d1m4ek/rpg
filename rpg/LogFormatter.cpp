#include "LogFormatter.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sstream>

namespace {

std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::string displayTimestamp(const std::string& iso) {
    std::string result = iso;
    std::replace(result.begin(), result.end(), 'T', ' ');
    return result;
}

std::string jsonEscape(const std::string& text) {
    std::ostringstream os;
    for (unsigned char c : text) {
        switch (c) {
        case '"':  os << "\\\""; break;
        case '\\': os << "\\\\"; break;
        case '\b': os << "\\b"; break;
        case '\f': os << "\\f"; break;
        case '\n': os << "\\n"; break;
        case '\r': os << "\\r"; break;
        case '\t': os << "\\t"; break;
        default:
            if (c < 0x20) {
                char buffer[8];
                std::snprintf(buffer, sizeof(buffer), "\\u%04x", c);
                os << buffer;
            } else {
                os << static_cast<char>(c);
            }
        }
    }
    return os.str();
}

// В CSV поля не должны содержать разделитель и переводы строк.
std::string csvClean(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        if (c == ';' || c == '\n' || c == '\r') c = ' ';
    }
    return result;
}

} // namespace

std::string TextFormatter::format(const LogEvent& event) const {
    std::ostringstream os;
    os << "[" << displayTimestamp(event.timestamp) << "] [" << event.level << "] ["
       << event.source << "] " << event.message;
    return os.str();
}

std::string JsonFormatter::format(const LogEvent& event) const {
    std::ostringstream os;
    os << "{\"timestamp\": \"" << jsonEscape(event.timestamp) << "\", \"level\": \""
       << jsonEscape(event.level) << "\", \"source\": \"" << jsonEscape(event.source)
       << "\", \"message\": \"" << jsonEscape(event.message) << "\"}";
    return os.str();
}

std::string CsvFormatter::format(const LogEvent& event) const {
    std::ostringstream os;
    os << csvClean(displayTimestamp(event.timestamp)) << ";" << csvClean(event.level) << ";"
       << csvClean(event.source) << ";" << csvClean(event.message);
    return os.str();
}

std::shared_ptr<ILogFormatter> createFormatter(const std::string& type) {
    const std::string key = lower(type);
    if (key == "text") return std::make_shared<TextFormatter>();
    if (key == "json") return std::make_shared<JsonFormatter>();
    if (key == "csv") return std::make_shared<CsvFormatter>();
    return nullptr;
}
