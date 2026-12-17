#pragma once
#include <memory>
#include <string>

#include "LogEvent.h"

// Adapter: интерфейс преобразования LogEvent в строку. Логгеры не знают
// конкретный формат, форматтеры не знают, куда пишется результат.
class ILogFormatter {
public:
    virtual ~ILogFormatter() = default;
    virtual std::string format(const LogEvent& event) const = 0;
    virtual const char* name() const = 0;
};

class TextFormatter : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
    const char* name() const override { return "text"; }
};

class JsonFormatter : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
    const char* name() const override { return "json"; }
};

class CsvFormatter : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
    const char* name() const override { return "csv"; }
};

// Фабричный метод: "text" | "json" | "csv" (регистр не важен), иначе nullptr.
std::shared_ptr<ILogFormatter> createFormatter(const std::string& type);
