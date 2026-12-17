#pragma once
#include <memory>
#include <string>

#include "Logger.h"

// Proxy: тот же интерфейс ILogger, что у логгеров. Владеет текущим логгером
// и форматтером, позволяет менять их в рантайме. Событие записывается
// ровно один раз: прокси не исполняет предметную операцию и не допускает
// вложенных прокси-логгеров (защита от дублирующих записей).
class LoggingProxy : public ILogger {
    std::unique_ptr<ILogger> currentLogger_;
    std::shared_ptr<ILogFormatter> formatter_;
    std::string lastError_;

public:
    LoggingProxy();
    LoggingProxy(std::shared_ptr<ILogFormatter> formatter, std::unique_ptr<ILogger> logger);
    ~LoggingProxy() override = default;

    void log(const LogEvent& event) override;
    void setFormatter(std::shared_ptr<ILogFormatter> formatter) override;

    // false — если логгер null или является вложенным LoggingProxy.
    bool setLogger(std::unique_ptr<ILogger> logger);

    // "console" | "file <путь>" | "null"; при ошибке текущий логгер не меняется.
    bool setLoggerFromString(const std::string& type, const std::string& argument = "");

    // "text" | "json" | "csv"; при ошибке текущий формат не меняется.
    bool setFormatterFromString(const std::string& type);

    std::string loggerName() const;
    std::string formatterName() const;
    std::shared_ptr<ILogFormatter> formatter() const { return formatter_; }
    const std::string& lastError() const { return lastError_; }

    const char* typeName() const override { return "proxy"; }
};
