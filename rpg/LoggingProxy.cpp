#include "LoggingProxy.h"

#include <algorithm>
#include <cctype>
#include <exception>

namespace {
std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}
} // namespace

LoggingProxy::LoggingProxy()
    : currentLogger_(std::make_unique<NullLogger>()),
      formatter_(std::make_shared<TextFormatter>()) {
}

LoggingProxy::LoggingProxy(std::shared_ptr<ILogFormatter> formatter,
                           std::unique_ptr<ILogger> logger)
    : currentLogger_(logger ? std::move(logger) : std::make_unique<NullLogger>()),
      formatter_(formatter ? std::move(formatter) : std::make_shared<TextFormatter>()) {
    if (currentLogger_) currentLogger_->setFormatter(formatter_);
}

void LoggingProxy::log(const LogEvent& event) {
    if (!currentLogger_ || !formatter_) return;
    currentLogger_->log(event); // получатель и формат уже выбраны прокси
}

void LoggingProxy::setFormatter(std::shared_ptr<ILogFormatter> formatter) {
    if (!formatter) return;
    formatter_ = std::move(formatter);
    if (currentLogger_) currentLogger_->setFormatter(formatter_);
}

bool LoggingProxy::setLogger(std::unique_ptr<ILogger> logger) {
    if (!logger) {
        lastError_ = "logger is null";
        return false;
    }
    if (dynamic_cast<LoggingProxy*>(logger.get()) != nullptr) {
        lastError_ = "nested LoggingProxy is not allowed";
        return false;
    }
    logger->setFormatter(formatter_);
    currentLogger_ = std::move(logger); // старый файловый логгер закрывается его деструктором
    lastError_.clear();
    return true;
}

bool LoggingProxy::setLoggerFromString(const std::string& type, const std::string& argument) {
    const std::string key = lower(type);
    if (key == "null") {
        return setLogger(std::make_unique<NullLogger>());
    }
    if (key == "console") {
        return setLogger(std::make_unique<ConsoleLogger>(formatter_));
    }
    if (key == "file") {
        if (argument.empty()) {
            lastError_ = "file logger requires a file name";
            return false;
        }
        try {
            auto file = std::make_unique<FileLogger>(argument, formatter_);
            return setLogger(std::move(file));
        } catch (const std::exception& e) {
            lastError_ = e.what();
            return false;
        }
    }
    lastError_ = "unknown logger '" + type + "'";
    return false;
}

bool LoggingProxy::setFormatterFromString(const std::string& type) {
    auto formatter = createFormatter(type);
    if (!formatter) {
        lastError_ = "unknown format '" + type + "'";
        return false;
    }
    setFormatter(std::move(formatter));
    lastError_.clear();
    return true;
}

std::string LoggingProxy::loggerName() const {
    return currentLogger_ ? currentLogger_->typeName() : "null";
}

std::string LoggingProxy::formatterName() const {
    return formatter_ ? formatter_->name() : "none";
}
