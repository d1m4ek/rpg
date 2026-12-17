#include "Handlers.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "GameFacade.h"

namespace {

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream stream(toLower(line));
    std::string token;
    while (stream >> token) tokens.push_back(token);
    return tokens;
}

// Токены без изменения регистра — для пути к файлу журнала.
std::vector<std::string> tokenizeRaw(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream stream(line);
    std::string token;
    while (stream >> token) tokens.push_back(token);
    return tokens;
}

bool isInteger(const std::string& token) {
    if (token.empty()) return false;
    std::size_t start = (token[0] == '-' || token[0] == '+') ? 1 : 0;
    if (start >= token.size()) return false;
    for (std::size_t i = start; i < token.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(token[i]))) return false;
    }
    return true;
}

bool parseInteger(const std::string& token, int& out) {
    if (!isInteger(token)) return false;
    out = std::atoi(token.c_str());
    return true;
}

// Формат координат: "x,y" без пробелов внутри.
bool parsePosition(const std::string& token, Position& out) {
    const std::size_t comma = token.find(',');
    if (comma == std::string::npos) return false;
    int x = 0;
    int y = 0;
    if (!parseInteger(token.substr(0, comma), x)) return false;
    if (!parseInteger(token.substr(comma + 1), y)) return false;
    out = Position{ x, y };
    return true;
}

} // namespace

CommandOutcome Handler::pass(const std::string& line) {
    if (next_) return next_->handle(line);

    CommandOutcome outcome;
    outcome.handled = false;
    outcome.ok = false;
    outcome.message = "Неизвестная команда. Введите help для списка команд.";
    return outcome;
}

CommandOutcome Handler::run(Command& command) {
    CommandOutcome outcome;
    outcome.handled = true;
    std::string message;
    outcome.ok = command.execute(*facade_, message);
    outcome.message = message;
    return outcome;
}

CommandOutcome Handler::failure(const std::string& message) {
    CommandOutcome outcome;
    outcome.handled = true;
    outcome.ok = false;
    outcome.message = message;
    return outcome;
}

CommandOutcome Handler::done(bool ok, const std::string& message) {
    CommandOutcome outcome;
    outcome.handled = true;
    outcome.ok = ok;
    outcome.message = message;
    return outcome;
}

// ---------- help ----------
CommandOutcome HelpHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || (tokens[0] != "help" && tokens[0] != "?")) return pass(line);
    if (tokens.size() != 1) return failure("Использование: help");
    return done(true, facade_->helpText());
}

// ---------- create <тип> at <x>,<y> ----------
CommandOutcome CreateHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "create") return pass(line);

    if (tokens.size() != 4 || tokens[2] != "at") {
        return failure("Использование: create <тип> at <x>,<y>. Пример: create swordsman at 2,2");
    }
    Position pos;
    if (!parsePosition(tokens[3], pos)) {
        return failure("Неверные координаты '" + tokens[3] + "'. Ожидается <x>,<y>, например 2,2");
    }
    CreateUnitCommand command(tokens[1], pos);
    return run(command);
}

// ---------- move unit <id> to <x>,<y> ----------
CommandOutcome MoveHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "move") return pass(line);

    if (tokens.size() != 5 || tokens[1] != "unit" || tokens[3] != "to") {
        return failure("Использование: move unit <id> to <x>,<y>. Пример: move unit 1 to 3,3");
    }
    int unitId = 0;
    if (!parseInteger(tokens[2], unitId)) {
        return failure("Неверный ID юнита '" + tokens[2] + "': ожидается целое число");
    }
    Position pos;
    if (!parsePosition(tokens[4], pos)) {
        return failure("Неверные координаты '" + tokens[4] + "'. Ожидается <x>,<y>, например 3,3");
    }
    MoveUnitCommand command(unitId, pos);
    return run(command);
}

// ---------- attack unit <id> target <id> ----------
CommandOutcome AttackHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "attack") return pass(line);

    if (tokens.size() != 5 || tokens[1] != "unit" || tokens[3] != "target") {
        return failure("Использование: attack unit <id> target <id>. Пример: attack unit 1 target 2");
    }
    int attackerId = 0;
    int targetId = 0;
    if (!parseInteger(tokens[2], attackerId)) {
        return failure("Неверный ID атакующего '" + tokens[2] + "': ожидается целое число");
    }
    if (!parseInteger(tokens[4], targetId)) {
        return failure("Неверный ID цели '" + tokens[4] + "': ожидается целое число");
    }
    if (attackerId == targetId) {
        return failure("Юнит не может атаковать сам себя");
    }
    AttackCommand command(attackerId, targetId);
    return run(command);
}

// ---------- collect unit <id> from <x>,<y> ----------
CommandOutcome CollectHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "collect") return pass(line);

    if (tokens.size() != 5 || tokens[1] != "unit" || tokens[3] != "from") {
        return failure("Использование: collect unit <id> from <x>,<y>. Пример: collect unit 1 from 1,2");
    }
    int unitId = 0;
    if (!parseInteger(tokens[2], unitId)) {
        return failure("Неверный ID юнита '" + tokens[2] + "': ожидается целое число");
    }
    Position pos;
    if (!parsePosition(tokens[4], pos)) {
        return failure("Неверные координаты '" + tokens[4] + "'. Ожидается <x>,<y>");
    }
    CollectResourceCommand command(unitId, pos);
    return run(command);
}

// ---------- heal unit <id> ----------
CommandOutcome HealHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "heal") return pass(line);

    if (tokens.size() != 3 || tokens[1] != "unit") {
        return failure("Использование: heal unit <id>. Пример: heal unit 1");
    }
    int unitId = 0;
    if (!parseInteger(tokens[2], unitId)) {
        return failure("Неверный ID юнита '" + tokens[2] + "': ожидается целое число");
    }
    HealCommand command(unitId);
    return run(command);
}

// ---------- build <тип> at <x>,<y> ----------
CommandOutcome BuildHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "build") return pass(line);

    if (tokens.size() != 4 || tokens[2] != "at") {
        return failure("Использование: build <тип> at <x>,<y>. Пример: build barracks at 3,3");
    }
    Position pos;
    if (!parsePosition(tokens[3], pos)) {
        return failure("Неверные координаты '" + tokens[3] + "'. Ожидается <x>,<y>");
    }
    BuildBuildingCommand command(tokens[1], pos);
    return run(command);
}

// ---------- research <улучшение> ----------
CommandOutcome ResearchHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "research") return pass(line);

    if (tokens.size() != 2) {
        return failure("Использование: research <улучшение>. Пример: research attack_upgrade");
    }
    ResearchCommand command(tokens[1]);
    return run(command);
}

// ---------- distribute <сумма> to building <id> ----------
CommandOutcome DistributeHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "distribute") return pass(line);

    if (tokens.size() != 5 || tokens[2] != "to" || tokens[3] != "building") {
        return failure("Использование: distribute <сумма> to building <id>. Пример: distribute 50 to building 1");
    }
    int amount = 0;
    if (!parseInteger(tokens[1], amount) || amount <= 0) {
        return failure("Неверная сумма '" + tokens[1] + "': ожидается положительное целое число");
    }
    int buildingId = 0;
    if (!parseInteger(tokens[4], buildingId)) {
        return failure("Неверный ID здания '" + tokens[4] + "': ожидается целое число");
    }
    DistributeResourcesCommand command(amount, buildingId);
    return run(command);
}

// ---------- produce <тип> in <id> ----------
CommandOutcome ProduceHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "produce") return pass(line);

    if (tokens.size() != 4 || tokens[2] != "in") {
        return failure("Использование: produce <тип> in <id здания>. Пример: produce swordsman in 1");
    }
    int buildingId = 0;
    if (!parseInteger(tokens[3], buildingId)) {
        return failure("Неверный ID здания '" + tokens[3] + "': ожидается целое число");
    }
    ProduceUnitCommand command(tokens[1], buildingId);
    return run(command);
}

// ---------- stats [раздел] ----------
CommandOutcome StatsHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "stats") return pass(line);

    if (tokens.size() > 2) {
        return failure("Использование: stats [units|buildings|resources|research]");
    }
    const std::string scope = tokens.size() == 2 ? tokens[1] : "";
    StatsCommand command(scope);
    return run(command);
}

// ---------- set_logger <console|file <путь>|null> ----------
CommandOutcome SetLoggerHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "set_logger") return pass(line);

    if (tokens.size() == 2) {
        const std::string& type = tokens[1];
        if (type == "console" || type == "null") {
            SetLoggerCommand command(type, "");
            return run(command);
        }
        if (type == "file") {
            return failure("Использование: set_logger file <путь>. Пример: set_logger file game.log");
        }
        return failure("Неизвестный логгер '" + type + "'. Доступно: console, file <путь>, null");
    }

    if (tokens.size() == 3 && tokens[1] == "file") {
        const std::vector<std::string> raw = tokenizeRaw(line);
        const std::string path = raw.size() == 3 ? raw[2] : tokens[2];
        SetLoggerCommand command("file", path);
        return run(command);
    }

    return failure("Использование: set_logger <console|file <путь>|null>");
}

// ---------- set_format <text|json|csv> ----------
CommandOutcome SetFormatHandler::handle(const std::string& line) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty() || tokens[0] != "set_format") return pass(line);

    if (tokens.size() != 2) {
        return failure("Использование: set_format <text|json|csv>");
    }
    const std::string& format = tokens[1];
    if (format != "text" && format != "json" && format != "csv") {
        return failure("Неизвестный формат '" + format + "'. Доступно: text, json, csv");
    }
    SetFormatCommand command(format);
    return run(command);
}
