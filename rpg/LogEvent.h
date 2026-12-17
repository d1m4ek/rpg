#pragma once
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

// Событие журналирования. Метка времени — локальная ISO-подобная строка
// "YYYY-MM-DDTHH:MM:SS"; текст и CSV показывают её с пробелом вместо 'T'.
struct LogEvent {
    std::string timestamp;
    std::string level;    // INFO, WARNING, ERROR, ALERT
    std::string source;   // USER, UNIT:<name>, BASE, COMBAT, ENV
    std::string message;

    LogEvent(std::string time, std::string lvl, std::string src, std::string msg)
        : timestamp(std::move(time)), level(std::move(lvl)),
          source(std::move(src)), message(std::move(msg)) {
    }

    LogEvent(std::string lvl, std::string src, std::string msg)
        : timestamp(getCurrentTimestamp()), level(std::move(lvl)),
          source(std::move(src)), message(std::move(msg)) {
    }

    static std::string getCurrentTimestamp() {
        const std::time_t now = std::time(nullptr);
        std::tm local{};
#ifdef _WIN32
        localtime_s(&local, &now);
#else
        localtime_r(&now, &local);
#endif
        std::ostringstream os;
        os << std::put_time(&local, "%Y-%m-%dT%H:%M:%S");
        return os.str();
    }
};
