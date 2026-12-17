#pragma once
#include <fstream>
#include <memory>
#include <string>

#include "LogFormatter.h"

// Интерфейс логгера: получатель уже отформатированного события.
class ILogger {
public:
    virtual ~ILogger() = default;
    virtual void log(const LogEvent& event) = 0;
    virtual void setFormatter(std::shared_ptr<ILogFormatter> formatter) = 0;
    virtual const char* typeName() const = 0;
};

// Ничего не делает — используется для отключения логирования.
class NullLogger : public ILogger {
public:
    void log(const LogEvent& event) override { (void)event; }
    void setFormatter(std::shared_ptr<ILogFormatter> formatter) override { (void)formatter; }
    const char* typeName() const override { return "null"; }
};

// Пишет в стандартный вывод.
class ConsoleLogger : public ILogger {
    std::shared_ptr<ILogFormatter> formatter_;
public:
    explicit ConsoleLogger(std::shared_ptr<ILogFormatter> formatter = nullptr);
    void log(const LogEvent& event) override;
    void setFormatter(std::shared_ptr<ILogFormatter> formatter) override;
    const char* typeName() const override { return "console"; }
};

// Владеет файлом по RAII: открывает в конструкторе, закрывает в деструкторе.
// Копирование и перемещение запрещены — владелец открытого ресурса один.
class FileLogger : public ILogger {
    std::ofstream out_;
    std::string path_;
    std::shared_ptr<ILogFormatter> formatter_;
    bool writeFailed_ = false;
public:
    // Бросает std::runtime_error, если файл не удалось открыть.
    explicit FileLogger(const std::string& path, std::shared_ptr<ILogFormatter> formatter = nullptr);
    ~FileLogger() override = default;

    FileLogger(const FileLogger&) = delete;
    FileLogger& operator=(const FileLogger&) = delete;
    FileLogger(FileLogger&&) = delete;
    FileLogger& operator=(FileLogger&&) = delete;

    void log(const LogEvent& event) override;
    void setFormatter(std::shared_ptr<ILogFormatter> formatter) override;
    const char* typeName() const override { return "file"; }

    bool isOpen() const { return out_.is_open(); }
    bool hasWriteError() const { return writeFailed_; }
    const std::string& path() const { return path_; }
    void flush() { out_.flush(); }
};
