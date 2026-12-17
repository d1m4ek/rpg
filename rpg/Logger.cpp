#include "Logger.h"

#include <iostream>
#include <stdexcept>

namespace {
std::shared_ptr<ILogFormatter> ensureFormatter(std::shared_ptr<ILogFormatter> formatter) {
    return formatter ? std::move(formatter) : std::make_shared<TextFormatter>();
}
} // namespace

ConsoleLogger::ConsoleLogger(std::shared_ptr<ILogFormatter> formatter)
    : formatter_(ensureFormatter(std::move(formatter))) {
}

void ConsoleLogger::setFormatter(std::shared_ptr<ILogFormatter> formatter) {
    formatter_ = ensureFormatter(std::move(formatter));
}

void ConsoleLogger::log(const LogEvent& event) {
    std::cout << formatter_->format(event) << '\n';
    if (!std::cout) {
        std::cerr << "[ConsoleLogger] write error\n";
    }
}

FileLogger::FileLogger(const std::string& path, std::shared_ptr<ILogFormatter> formatter)
    : out_(path, std::ios::out | std::ios::trunc),
      path_(path),
      formatter_(ensureFormatter(std::move(formatter))) {
    if (!out_.is_open()) {
        throw std::runtime_error("FileLogger: cannot open file '" + path + "'");
    }
}

void FileLogger::setFormatter(std::shared_ptr<ILogFormatter> formatter) {
    formatter_ = ensureFormatter(std::move(formatter));
}

void FileLogger::log(const LogEvent& event) {
    out_ << formatter_->format(event) << '\n';
    out_.flush();
    if (!out_) {
        if (!writeFailed_) {
            writeFailed_ = true;
            std::cerr << "[FileLogger] write error: " << path_ << "\n";
        }
    }
}
