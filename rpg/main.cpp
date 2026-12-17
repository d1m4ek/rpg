#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "Base.h"
#include "GameFacade.h"
#include "GameField.h"
#include "GameMediator.h"
#include "LogFormatter.h"
#include "Logger.h"
#include "LoggingProxy.h"
#include "UnitFactory.h"

namespace {

void section(const std::string& title) {
    std::cout << "\n=== " << title << " ===\n";
}

void expect(bool condition, const std::string& text) {
    std::cout << (condition ? "[OK]   " : "[FAIL] ") << text << "\n";
}

// Перехватывает консольный вывод на время действия (для проверки логов).
std::string captureStdout(const std::function<void()>& action) {
    std::ostringstream captured;
    std::streambuf* old = std::cout.rdbuf(captured.rdbuf());
    action();
    std::cout.rdbuf(old);
    return captured.str();
}

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}

int countOccurrences(const std::string& text, const std::string& needle) {
    int count = 0;
    std::size_t pos = 0;
    while ((pos = text.find(needle, pos)) != std::string::npos) {
        ++count;
        pos += needle.size();
    }
    return count;
}

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (char c : line) {
        if (c == ';') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    fields.push_back(current);
    return fields;
}

struct FlatJson {
    bool ok = false;
    std::string timestamp;
    std::string level;
    std::string source;
    std::string message;
};

// Разбор JSON-строки "..." с escape-последовательностями (обратный тест).
bool parseJsonString(const std::string& s, std::size_t& pos, std::string& out) {
    if (pos >= s.size() || s[pos] != '"') return false;
    ++pos;
    std::string result;
    while (pos < s.size()) {
        const char c = s[pos++];
        if (c == '"') {
            out = result;
            return true;
        }
        if (static_cast<unsigned char>(c) < 0x20) return false; // сырой control-символ запрещён
        if (c != '\\') {
            result.push_back(c);
            continue;
        }
        if (pos >= s.size()) return false;
        const char e = s[pos++];
        switch (e) {
        case '"':  result.push_back('"'); break;
        case '\\': result.push_back('\\'); break;
        case '/':  result.push_back('/'); break;
        case 'b':  result.push_back('\b'); break;
        case 'f':  result.push_back('\f'); break;
        case 'n':  result.push_back('\n'); break;
        case 'r':  result.push_back('\r'); break;
        case 't':  result.push_back('\t'); break;
        case 'u': {
            if (pos + 4 > s.size()) return false;
            int code = 0;
            for (int i = 0; i < 4; ++i) {
                const char h = s[pos++];
                int v = 0;
                if (h >= '0' && h <= '9') v = h - '0';
                else if (h >= 'a' && h <= 'f') v = h - 'a' + 10;
                else if (h >= 'A' && h <= 'F') v = h - 'A' + 10;
                else return false;
                code = code * 16 + v;
            }
            if (code < 0x80) {
                result.push_back(static_cast<char>(code));
            } else if (code < 0x800) {
                result.push_back(static_cast<char>(0xC0 | (code >> 6)));
                result.push_back(static_cast<char>(0x80 | (code & 0x3F)));
            } else {
                result.push_back(static_cast<char>(0xE0 | (code >> 12)));
                result.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                result.push_back(static_cast<char>(0x80 | (code & 0x3F)));
            }
            break;
        }
        default:
            return false;
        }
    }
    return false;
}

FlatJson parseFlatJson(const std::string& line) {
    FlatJson result;
    std::size_t pos = 0;
    auto skip = [&]() {
        while (pos < line.size() && (line[pos] == ' ' || line[pos] == '\t' ||
                                     line[pos] == '\r' || line[pos] == '\n')) {
            ++pos;
        }
    };
    skip();
    if (pos >= line.size() || line[pos] != '{') return result;
    ++pos;
    for (;;) {
        skip();
        std::string key;
        if (!parseJsonString(line, pos, key)) return result;
        skip();
        if (pos >= line.size() || line[pos] != ':') return result;
        ++pos;
        skip();
        std::string value;
        if (!parseJsonString(line, pos, value)) return result;
        if (key == "timestamp") result.timestamp = value;
        else if (key == "level") result.level = value;
        else if (key == "source") result.source = value;
        else if (key == "message") result.message = value;
        else return result;
        skip();
        if (pos < line.size() && line[pos] == ',') {
            ++pos;
            continue;
        }
        if (pos < line.size() && line[pos] == '}') {
            ++pos;
            break;
        }
        return result;
    }
    skip();
    if (pos != line.size()) return result;
    result.ok = true;
    return result;
}

void setupLandscape(GameField& field) {
    for (int x = 0; x < field.width(); ++x) {
        field.placeTerrain(x, 5, std::make_shared<Swamp>());  // полоса болота
        field.placeTerrain(x, 6, std::make_shared<Forest>()); // полоса леса
    }
    for (int y = 0; y < 5; ++y) {
        field.placeTerrain(8, y, std::make_shared<Mountain>()); // стена гор
    }
}

void placeObjects(GameField& field) {
    field.placeObject(1, 2, std::make_shared<TreasureChest>());
    field.placeObject(2, 2, std::make_shared<Trap>());
    field.placeObject(3, 2, std::make_shared<EnergySource>());
    field.placeObject(4, 3, std::make_shared<Altar>());
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const InfantryFactory infantry;
    const ArcherFactory archers;
    const CavalryFactory cavalry;

    // ---------------------------------------------------------------------
    section("Сценарий 1: база, фабрики, поле");
    GameField field(15, 10, 12);
    setupLandscape(field);
    placeObjects(field);

    Base base(field, 1000, 3, 10, 500);
    base.createUnit(infantry, true, { 1, 1 });
    base.createUnit(archers, true, { 3, 1 });
    base.createUnit(cavalry, true, { 5, 1 });
    field.draw(std::cout);

    Unit* swordsman = field.unitAt({ 1, 1 });
    Unit* archer = field.unitAt({ 3, 1 });
    Unit* cataphract = field.unitAt({ 5, 1 });

    // ---------------------------------------------------------------------
    section("Сценарий 2: ландшафт, скорость и отказ прокси");
    std::cout << "Множители скорости: равнина="
              << field.terrainAt({ 0, 0 })->getSpeedMultiplier()
              << ", лес=" << field.terrainAt({ 0, 6 })->getSpeedMultiplier()
              << ", болото=" << field.terrainAt({ 0, 5 })->getSpeedMultiplier()
              << ", горы проходимы=" << (field.terrainAt({ 8, 0 })->isPassable() ? "да" : "нет")
              << "\n";

    std::string reason;
    auto moveTo = [&](Unit& unit, Position target) {
        reason.clear();
        const bool ok = field.tryMoveUnit(unit, target, &reason);
        std::cout << (ok ? "[move] " : "[move отказан] ") << unit.name() << " -> ("
                  << target.x << "," << target.y << ")"
                  << (ok ? "" : (": " + reason)) << "\n";
        std::cout << "       позиция юнита: (" << unit.position().x << ","
                  << unit.position().y << ")\n";
        return ok;
    };

    std::cout << "\n-- равнина: пехота проходит 3 клетки --\n";
    expect(moveTo(*swordsman, { 2, 4 }), "пехота прошла 3 клетки по равнине");

    std::cout << "\n-- болото: замедление до 1 клетки --\n";
    expect(moveTo(*swordsman, { 2, 5 }), "шаг в болото разрешён");
    expect(!moveTo(*swordsman, { 5, 5 }), "рывок на 3 клетки по болоту запрещён");
    const Position beforeMountain = swordsman->position();

    std::cout << "\n-- горы: непроходимы, позиция не меняется --\n";
    expect(!moveTo(*swordsman, { 8, 4 }), "вход в горы запрещён");
    expect(swordsman->position() == beforeMountain, "позиция после отказа не изменилась");

    std::cout << "\n-- лес: конница не проходит, стрелки замедляются --\n";
    expect(!moveTo(*cataphract, { 5, 6 }), "конница не может войти в лес");
    expect(cataphract->position() == Position{ 5, 1 }, "позиция конницы не изменилась");
    expect(moveTo(*archer, { 3, 4 }), "стрелок прошёл по равнине");
    expect(moveTo(*archer, { 3, 6 }), "стрелок вошёл в лес (дальность 2)");
    expect(!moveTo(*archer, { 6, 6 }), "рывок на 3 клетки по лесу запрещён");

    // ---------------------------------------------------------------------
    section("Сценарий 3: нейтральные объекты и стратегии");
    GameField objectField(8, 6, 6);
    placeObjects(objectField);
    Base objectBase(objectField, 800, 4, 10, 0);
    objectBase.createUnit(infantry, true, { 1, 1 });
    objectBase.createUnit(archers, true, { 2, 1 });
    objectBase.createUnit(cavalry, true, { 3, 1 });

    Unit* warrior = objectField.unitAt({ 1, 1 });
    Unit* shooter = objectField.unitAt({ 2, 1 });
    Unit* rider = objectField.unitAt({ 3, 1 });

    std::cout << "\n-- сундук: ресурсы (одноразово) --\n";
    objectField.tryMoveUnit(*warrior, { 1, 2 });
    expect(objectField.interactWithObject(*warrior, { 1, 2 }), "сундук открыт");
    expect(objectBase.resources() == 150, "ресурсы базы увеличились на 150");
    expect(!objectField.interactWithObject(*warrior, { 1, 2 }), "повторное открытие невозможно");

    std::cout << "\n-- ловушка: урон --\n";
    std::cout << "HP до ловушки: " << shooter->healthValue() << "\n";
    objectField.tryMoveUnit(*shooter, { 2, 2 });
    expect(objectField.interactWithObject(*shooter, { 2, 2 }), "ловушка сработала");
    expect(shooter->healthValue() == 40, "здоровье уменьшилось на 30");

    std::cout << "\n-- источник: лечение с пределом максимума --\n";
    objectField.tryMoveUnit(*shooter, { 3, 2 });
    objectField.interactWithObject(*shooter, { 3, 2 });
    expect(shooter->healthValue() == 65, "вылечено 25 HP");
    objectField.interactWithObject(*shooter, { 3, 2 });
    expect(shooter->healthValue() == 70, "лечение ограничено максимумом");
    expect(!objectField.interactWithObject(*shooter, { 3, 2 }), "на полном HP эффекта нет");

    std::cout << "\n-- алтарь: разные стратегии для разных категорий --\n";
    objectField.tryMoveUnit(*shooter, { 4, 3 });
    std::cout << "Стрелок до усиления: ATK=" << shooter->effectiveAttack()
              << " ARM=" << shooter->effectiveArmor() << "\n";
    objectField.interactWithObject(*shooter, { 4, 3 });
    std::cout << "Стрелок после усиления: ATK=" << shooter->effectiveAttack()
              << " ARM=" << shooter->effectiveArmor() << "\n";
    expect(shooter->effectiveAttack() == 27, "стрелок получил +5 к атаке");

    objectField.tryMoveUnit(*shooter, { 4, 4 });
    std::cout << "Конница до усиления: ATK=" << rider->effectiveAttack()
              << " ARM=" << rider->effectiveArmor() << "\n";
    objectField.tryMoveUnit(*rider, { 4, 3 });
    objectField.interactWithObject(*rider, { 4, 3 });
    std::cout << "Конница после усиления: ATK=" << rider->effectiveAttack()
              << " ARM=" << rider->effectiveArmor() << "\n";
    expect(rider->effectiveAttack() == 27 && rider->effectiveArmor() == 20,
           "для конницы выбрана другая стратегия (+3 ATK, +2 ARM)");

    std::cout << "\n-- длительность усиления (3 хода) --\n";
    for (int turn = 1; turn <= 3; ++turn) {
        objectField.advanceTurn();
        std::cout << "ход " << turn << ": бафф у стрелка активен="
                  << (shooter->hasBuff() ? "да" : "нет")
                  << ", ATK=" << shooter->effectiveAttack() << "\n";
    }
    expect(!shooter->hasBuff() && shooter->effectiveAttack() == 22, "бафф истёк через 3 хода");

    // ---------------------------------------------------------------------
    section("Сценарий 4: гибель, лимит и Observer");
    GameField battleField(10, 8, 4);
    Base battleBase(battleField, 600, 2, 10, 0);
    battleBase.createUnit(infantry, true, { 1, 1 });
    battleBase.createUnit(archers, true, { 3, 1 });
    expect(!battleBase.createUnit(cavalry, true, { 5, 1 }), "лимит базы (2) не позволяет третьего");

    Unit* fighter = battleField.unitAt({ 1, 1 });
    Unit* victim = battleField.unitAt({ 3, 1 });
    std::cout << "\nБой: " << fighter->name() << " против " << victim->name() << "\n";
    int hits = 0;
    while (victim->isAlive() && hits < 100) {
        battleField.attack(*fighter, *victim);
        ++hits;
    }
    expect(!victim->isAlive(), "цель погибла за " + std::to_string(hits) + " ударов");
    expect(battleBase.currentUnits() == 1, "лимит освобождён (осталось 1/2)");

    const int unitsAfterDeath = battleBase.currentUnits();
    victim->takeDamage(9999); // повторного события Destroyed быть не должно
    expect(battleBase.currentUnits() == unitsAfterDeath, "повторного освобождения лимита нет");

    expect(battleBase.createUnit(cavalry, true, { 5, 1 }), "новый юнит создан после освобождения лимита");
    expect(battleBase.currentUnits() == 2, "учёт базы снова 2/2");

    expect(battleField.unitAt({ 3, 1 }) == victim, "труп пока занимает клетку");
    battleField.cleanupDeadUnits();
    expect(battleField.unitAt({ 3, 1 }) == nullptr, "после cleanup клетка освобождена");

    const int riderId = battleField.unitAt({ 5, 1 })->id();
    expect(battleBase.removeUnit(riderId), "юнит снят с поля базой");
    expect(battleBase.currentUnits() == 1, "учёт базы после удаления 1/2");

    // ---------------------------------------------------------------------
    section("Сценарий 5: копия поля — независимые юниты и объекты");
    GameField copyField(6, 6, 4);
    copyField.placeObject(1, 1, std::make_shared<TreasureChest>());
    Base copyBase(copyField, 500, 2, 5, 0);
    copyBase.createUnit(infantry, true, { 0, 0 });

    Unit* original = copyField.unitAt({ 0, 0 });
    GameField fieldCopy = copyField;
    Unit* clone = fieldCopy.unitAt({ 0, 0 });

    std::cout << "Оригинал: #" << original->id() << " HP=" << original->healthValue()
              << ", копия: #" << clone->id() << " HP=" << clone->healthValue() << "\n";
    expect(original->id() != clone->id(), "у клона собственный ID");

    clone->takeDamage(10);
    expect(clone->healthValue() == 90, "клон потерял 10 HP");
    expect(original->healthValue() == 100, "здоровье оригинала не изменилось");

    fieldCopy.tryMoveUnit(*clone, { 1, 1 });
    fieldCopy.interactWithObject(*clone, { 1, 1 });
    expect(clone->loot() == 150, "клон собрал 150 ресурсов");
    expect(copyField.objectAt({ 1, 1 }) != nullptr && !copyField.objectAt({ 1, 1 })->isUsed(),
           "сундук оригинала не опустошён");
    expect(copyBase.currentUnits() == 1 && copyBase.resources() == 0,
           "подписки копии не влияют на учёт и ресурсы базы оригинала");

    int counterA = 0;
    int counterB = 0;
    for (const Unit& unit : fieldCopy) { (void)unit; ++counterA; }
    for (const Unit& unit : fieldCopy) { (void)unit; ++counterB; }
    expect(counterA == static_cast<int>(fieldCopy.unitCount()), "обход копии перебрал всех юнитов");
    expect(counterA == counterB, "два обхода независимы");

    // ---------------------------------------------------------------------
    section("Сценарий 6: ошибки — граница, занятая клетка, лимит, удаление");
    GameField errorField(4, 4, 2);
    std::string error;
    bool added = false;

    added = errorField.tryAddUnit(std::make_unique<Swordsman>(Position{ 20, 20 }), &error);
    expect(!added, "юнит за границей не добавлен: " + error);
    expect(errorField.empty(), "поле осталось пустым");

    error.clear();
    added = errorField.tryAddUnit(std::make_unique<Swordsman>(Position{ 1, 1 }), &error);
    expect(added, "юнит добавлен в (1,1)");

    error.clear();
    added = errorField.tryAddUnit(std::make_unique<Spearman>(Position{ 1, 1 }), &error);
    expect(!added, "занятая клетка: " + error);

    error.clear();
    added = errorField.tryAddUnit(std::make_unique<Spearman>(Position{ 2, 2 }), &error);
    expect(added, "второй юнит добавлен в (2,2)");

    error.clear();
    added = errorField.tryAddUnit(std::make_unique<Swordsman>(Position{ 3, 3 }), &error);
    expect(!added, "лимит поля: " + error);

    expect(!errorField.removeUnitById(999), "удаление несуществующего юнита отклонено");

    Unit* lone = errorField.unitAt({ 1, 1 });
    error.clear();
    bool moved = errorField.tryMoveUnit(*lone, { 9, 9 }, &error);
    expect(!moved, "перенос за границу: " + error);
    expect(lone->position() == Position{ 1, 1 }, "неудачный перенос не меняет позицию");

    error.clear();
    moved = errorField.tryMoveUnit(*lone, { 2, 2 }, &error);
    expect(!moved, "перенос на занятую клетку: " + error);
    expect(lone->position() == Position{ 1, 1 }, "позиция сохранилась после отказа");

    // ---------------------------------------------------------------------
    section("Сценарий 7: команды — управление юнитами (Command + Chain of Responsibility)");
    GameField commandField(10, 8, 8);
    commandField.placeObject(1, 2, std::make_shared<TreasureChest>());
    Base commandBase(commandField, 800, 8, 10, 500);
    GameMediator commandMediator(commandField, commandBase);
    GameFacade commandFacade(commandMediator);

    auto runOk = [](GameFacade& facade, const std::string& line, const std::string& what) {
        const CommandOutcome outcome = facade.processInput(line);
        expect(outcome.handled && outcome.ok, what);
        return outcome;
    };
    auto runFail = [](GameFacade& facade, const std::string& line, const std::string& what) {
        const CommandOutcome outcome = facade.processInput(line);
        expect(outcome.handled && !outcome.ok, what);
        return outcome;
    };

    runOk(commandFacade, "create swordsman at 1,1", "create swordsman");
    runOk(commandFacade, "create lightarcher at 3,1", "create lightarcher");

    Unit* warriorC = commandField.unitAt({ 1, 1 });
    Unit* shooterC = commandField.unitAt({ 3, 1 });
    const std::string wid = std::to_string(warriorC->id());
    const std::string sid = std::to_string(shooterC->id());

    runOk(commandFacade, "move unit " + wid + " to 1,2", "move unit");
    runOk(commandFacade, "collect unit " + wid + " from 1,2", "collect ресурсов из сундука");
    runFail(commandFacade, "collect unit " + wid + " from 1,2", "повторный сбор отклонён");
    runOk(commandFacade, "attack unit " + wid + " target " + sid, "attack");
    runOk(commandFacade, "heal unit " + sid, "heal");
    runFail(commandFacade, "heal unit " + sid, "лечение на полном HP отклонено");
    runFail(commandFacade, "move unit " + sid + " to 1,2", "перенос на занятую клетку отклонён");
    expect(shooterC->position() == Position{ 3, 1 }, "позиция после отказа не изменилась");
    runFail(commandFacade, "attack unit " + wid + " target 999", "несуществующая цель");
    runFail(commandFacade, "create", "неверные аргументы известной команды");
    const CommandOutcome unknownOutcome = commandFacade.processInput("teleport unit 1 to 0,0");
    expect(!unknownOutcome.handled, "неизвестная команда не распознана цепочкой");
    const CommandOutcome helpOutcome = runOk(commandFacade, "help", "help показывает грамматику");
    expect(helpOutcome.message.find("create") != std::string::npos, "в справке есть команда create");
    runOk(commandFacade, "stats", "stats");

    // ---------------------------------------------------------------------
    section("Сценарий 8: база — строительство, исследования, производство");
    GameField economyField(10, 8, 8);
    Base economyBase(economyField, 900, 8, 10, 500);
    GameMediator economyMediator(economyField, economyBase);
    GameFacade economyFacade(economyMediator);

    runOk(economyFacade, "build barracks at 5,5", "строительство казарм");
    expect(economyBase.resources() == 300, "списано 200 ресурсов");
    runFail(economyFacade, "build barracks at 5,5", "стройка на занятой клетке отклонена");
    runFail(economyFacade, "build barracks at 20,20", "стройка за границей отклонена");
    runFail(economyFacade, "build castle at 6,6", "неизвестный тип здания");
    expect(economyBase.resources() == 300, "отказы не списали ресурсы");

    runOk(economyFacade, "create spearman at 1,1", "юнит для боя");
    runOk(economyFacade, "create lightarcher at 2,1", "цель для боя");
    runFail(economyFacade, "create swordsman at 5,5", "юнит не ставится на клетку здания");
    runFail(economyFacade,
            "move unit " + std::to_string(economyField.unitAt({ 1, 1 })->id()) + " to 5,5",
            "юнит не входит на клетку здания");

    runOk(economyFacade, "distribute 50 to building 1", "распределение ресурсов зданию");
    expect(economyBase.resources() == 250, "ресурсы базы уменьшились на 50");
    runFail(economyFacade, "produce swordsman in 1", "производство без материалов отклонено");
    expect(economyBase.currentUnits() == 2, "отказ производства не создал юнита");

    runOk(economyFacade, "distribute 100 to building 1", "вторая передача ресурсов");
    runOk(economyFacade, "produce swordsman in 1", "производство юнита в казармах");
    expect(economyField.unitAt({ 4, 4 }) != nullptr, "юнит появился рядом с казармами");

    runOk(economyFacade, "research attack_upgrade", "исследование attack_upgrade");
    expect(economyBase.resources() == 50, "списано 100 ресурсов на исследование");

    Unit* attackerE = economyField.unitAt({ 1, 1 });
    Unit* defenderE = economyField.unitAt({ 2, 1 });
    runOk(economyFacade,
          "attack unit " + std::to_string(attackerE->id()) + " target " +
              std::to_string(defenderE->id()),
          "атака с бонусом исследования");
    expect(defenderE->healthValue() == 53,
           "урон 17 = 20 (атака) + 1 (исследование) - 4 (броня), броня учтена один раз");

    runFail(economyFacade, "research attack_upgrade", "второе исследование без ресурсов отклонено");
    std::string researchText;
    economyFacade.getStats("research", researchText);
    expect(researchText.find("уровень 1") != std::string::npos,
           "уровень исследования не изменился после отказа");
    runOk(economyFacade, "stats buildings", "stats buildings");
    runOk(economyFacade, "stats resources", "stats resources");

    section("Сценарий 9: повтор статистики не меняет игру");
    std::string statsBefore;
    std::string statsAfter;
    economyFacade.getStats("", statsBefore);
    const int hpBefore = defenderE->healthValue();
    economyFacade.getStats("", statsAfter);
    expect(statsBefore == statsAfter, "повторный stats даёт тот же результат");
    expect(defenderE->healthValue() == hpBefore, "показ статистики не изменил здоровье");
    expect(economyBase.resources() == 50, "показ статистики не изменил ресурсы");

    // ---------------------------------------------------------------------
    section("Сценарий 10: логирование в консоль (text)");
    GameField logField(10, 8, 8);
    logField.placeObject(1, 2, std::make_shared<TreasureChest>());
    Base logBase(logField, 800, 8, 10, 500);
    GameMediator logMediator(logField, logBase);
    auto logging = std::make_shared<LoggingProxy>();
    GameFacade logFacade(logMediator);
    logFacade.setLogger(logging);

    runOk(logFacade, "set_logger console", "логгер console выбран");
    runOk(logFacade, "set_format text", "формат text выбран");
    runOk(logFacade, "create swordsman at 1,1", "create логируется");
    Unit* logSwordsman = logField.unitAt({ 1, 1 });
    const std::string logSid = std::to_string(logSwordsman->id());
    runOk(logFacade, "move unit " + logSid + " to 1,2", "move логируется");
    runOk(logFacade, "collect unit " + logSid + " from 1,2", "активация объекта логируется");
    expect(logBase.resources() == 650, "сундук пополнил ресурсы базы");
    runOk(logFacade, "create lightarcher at 3,1", "create второго юнита");
    Unit* logArcher = logField.unitAt({ 3, 1 });
    const std::string logAid = std::to_string(logArcher->id());
    runOk(logFacade, "attack unit " + logSid + " target " + logAid, "атака логируется");
    runOk(logFacade, "heal unit " + logAid, "лечение логируется");
    expect(logArcher->healthValue() == 70, "лечение вернуло здоровье к максимуму");
    logField.placeTerrain(9, 7, std::make_shared<Swamp>());
    logBase.applyDamage(5000);
    expect(logBase.health() == 0, "база уничтожена (ALERT в журнале)");

    // ---------------------------------------------------------------------
    section("Сценарий 11: логирование в файл (JSON)");
    GameField jsonField(10, 8, 8);
    Base jsonBase(jsonField, 800, 8, 10, 500);
    GameMediator jsonMediator(jsonField, jsonBase);
    auto jsonLogging = std::make_shared<LoggingProxy>();
    GameFacade jsonFacade(jsonMediator);
    jsonFacade.setLogger(jsonLogging);
    const std::string jsonFile = "lab4_log.json";
    runOk(jsonFacade, "set_logger file " + jsonFile, "логгер file выбран");
    runOk(jsonFacade, "set_format json", "формат json выбран");
    runOk(jsonFacade, "build barracks at 5,5", "build пишется в JSON");
    runOk(jsonFacade, "create swordsman at 1,1", "create пишется в JSON");
    runOk(jsonFacade, "set_logger null", "смена логгера закрывает файл");
    const std::string jsonText = readFile(jsonFile);
    int jsonRecords = 0;
    {
        std::istringstream lines(jsonText);
        std::string line;
        while (std::getline(lines, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty() && line.front() == '{' && line.back() == '}') ++jsonRecords;
        }
    }
    expect(jsonRecords == 4, "в файле 4 JSON-записи (USER и BASE по два раза)");
    expect(jsonText.find("\"source\": \"USER\"") != std::string::npos, "JSON содержит USER");
    expect(jsonText.find("\"source\": \"BASE\"") != std::string::npos, "JSON содержит BASE");
    expect(jsonText.find("\"timestamp\": \"20") != std::string::npos, "JSON содержит ISO-метку времени");

    // ---------------------------------------------------------------------
    section("Сценарий 12: NullLogger и повторное включение");
    GameField nullField(10, 8, 8);
    Base nullBase(nullField, 800, 8, 10, 500);
    GameMediator nullMediator(nullField, nullBase);
    auto nullLogging = std::make_shared<LoggingProxy>();
    GameFacade nullFacade(nullMediator);
    nullFacade.setLogger(nullLogging);
    runOk(nullFacade, "set_logger null", "логгер выключен");
    CommandOutcome nullOutcome;
    const std::string capturedNull = captureStdout([&]() {
        nullOutcome = nullFacade.processInput("create swordsman at 1,1");
    });
    expect(nullOutcome.handled && nullOutcome.ok, "команда выполняется без журнала");
    expect(nullField.unitAt({ 1, 1 }) != nullptr, "юнит создан при NullLogger");
    expect(capturedNull.find("[INFO] [USER]") == std::string::npos, "при NullLogger нет записей журнала");
    runOk(nullFacade, "set_logger console", "логгер включён повторно");
    const std::string capturedOn = captureStdout([&]() {
        nullFacade.processInput("stats");
    });
    expect(capturedOn.find("[INFO] [USER] stats") != std::string::npos,
           "после повторного включения USER-запись есть");

    // ---------------------------------------------------------------------
    section("Сценарий 13: переключение форматов на лету (CSV → text)");
    GameField swField(10, 8, 8);
    Base swBase(swField, 800, 8, 10, 500);
    GameMediator swMediator(swField, swBase);
    auto swLogging = std::make_shared<LoggingProxy>();
    GameFacade swFacade(swMediator);
    swFacade.setLogger(swLogging);
    const std::string csvFile = "lab4_log.csv";
    runOk(swFacade, "set_logger file " + csvFile, "файл для смены форматов выбран");
    runOk(swFacade, "set_format csv", "формат CSV");
    runOk(swFacade, "create swordsman at 1,1", "create в CSV");
    Unit* swUnit = swField.unitAt({ 1, 1 });
    const std::string swId = std::to_string(swUnit->id());
    runOk(swFacade, "move unit " + swId + " to 1,2", "move в CSV");
    runOk(swFacade, "set_format text", "переключение на text");
    runOk(swFacade, "move unit " + swId + " to 1,3", "move в text");
    runFail(swFacade, "set_format xml", "неизвестный формат отклонён");
    runFail(swFacade, "set_logger file C:/definitely/missing/dir/log.txt", "недоступный файл отклонён");
    runOk(swFacade, "move unit " + swId + " to 1,4", "после ошибок логируется прежний файл/формат");
    runOk(swFacade, "set_logger null", "файл закрыт");
    const std::string swText = readFile(csvFile);
    expect(swText.find(";INFO;USER;") != std::string::npos, "в файле есть CSV-запись");
    expect(swText.find("[INFO] [USER]") != std::string::npos, "в файле есть text-запись");
    expect(swText.find("move unit " + swId + " to 1,4") != std::string::npos,
           "после ошибок запись попала в прежний файл");

    // ---------------------------------------------------------------------
    section("Сценарий 14: форматтеры, operator<<, RAII, вложенный прокси");
    const LogEvent fixed("2025-05-08T14:23:01", "INFO", "USER", "move unit 1 to (5,5)");
    expect(TextFormatter().format(fixed) ==
               "[2025-05-08 14:23:01] [INFO] [USER] move unit 1 to (5,5)",
           "TextFormatter: [timestamp] [level] [source] message");

    const std::string jsonLine = JsonFormatter().format(fixed);
    expect(jsonLine.find("\"timestamp\": \"2025-05-08T14:23:01\"") != std::string::npos &&
               jsonLine.find("\"source\": \"USER\"") != std::string::npos,
           "JsonFormatter: поля timestamp/level/source/message");

    const LogEvent tricky("2025-05-08T14:23:01", "INFO", "USER", "say \"hi\"\\ path\nnew line");
    const std::string escapedJson = JsonFormatter().format(tricky);
    expect(escapedJson.find("\\\"hi\\\"") != std::string::npos &&
               escapedJson.find("\\\\") != std::string::npos &&
               escapedJson.find("\\n") != std::string::npos,
           "JSON экранирует кавычки, обратный слэш и перевод строки");
    expect(escapedJson.find('\n') == std::string::npos, "JSON-запись не содержит сырого перевода строки");

    const LogEvent csvEvent("2025-05-08T14:23:01", "INFO", "USER", "a;b\nc");
    expect(CsvFormatter().format(csvEvent) == "2025-05-08 14:23:01;INFO;USER;a b c",
           "CSV заменяет ';' и перевод строки на пробел");

    expect(createFormatter("text") && createFormatter("json") && createFormatter("csv") &&
               !createFormatter("xml"),
           "createFormatter: text/json/csv и nullptr для неизвестного");

    Unit* reprUnit = nullField.unitAt({ 1, 1 });
    std::ostringstream repr;
    if (reprUnit) repr << *reprUnit;
    expect(repr.str().find("Swordsman") != std::string::npos, "operator<< для Unit");
    repr.str("");
    repr.clear();
    repr << nullBase;
    expect(repr.str().find("Base(") != std::string::npos, "operator<< для Base");
    repr.str("");
    repr.clear();
    const TreasureChest chest;
    repr << chest;
    expect(repr.str().find("TreasureChest") != std::string::npos, "operator<< для NeutralObject");

    LoggingProxy outerProxy;
    expect(!outerProxy.setLogger(std::make_unique<LoggingProxy>()),
           "вложенный LoggingProxy отклонён (нет дублей записей)");

    const std::string raiiFile = "lab4_raii.log";
    {
        std::ofstream wipe(raiiFile, std::ios::trunc);
        FileLogger fileLogger(raiiFile, std::make_shared<TextFormatter>());
        fileLogger.log(fixed);
        expect(fileLogger.isOpen(), "FileLogger открыт в конструкторе");
    } // деструктор закрыл файл
    expect(readFile(raiiFile).find("[INFO] [USER] move unit 1 to (5,5)") != std::string::npos,
           "RAII: файл записан и закрыт при выходе из области");
    bool openFailed = false;
    try {
        FileLogger bad("C:/definitely/missing/dir/log.txt");
    } catch (const std::exception&) {
        openFailed = true;
    }
    expect(openFailed, "FileLogger сообщает об ошибке открытия файла");

    GameField baseLogField(6, 6, 2);
    Base baseLogBase(baseLogField, 10, 2, 0, 0);
    GameMediator baseLogMediator(baseLogField, baseLogBase);
    auto baseLogging = std::make_shared<LoggingProxy>();
    GameFacade baseLogFacade(baseLogMediator);
    baseLogFacade.setLogger(baseLogging);
    runOk(baseLogFacade, "set_logger console", "логгер для базы (console)");
    const std::string capturedBase = captureStdout([&]() { baseLogBase.applyDamage(9999); });
    expect(capturedBase.find("[ALERT] [BASE] base destroyed!") != std::string::npos,
           "ALERT при уничтожении базы");

    // ---------------------------------------------------------------------
    section("Сценарий 15: Destroyed один раз, экранирование JSON/CSV, operator<<");
    {
        GameField dupField(10, 8, 8);
        Base dupBase(dupField, 800, 8, 10, 500);
        GameMediator dupMediator(dupField, dupBase);
        auto dupLogging = std::make_shared<LoggingProxy>();
        GameFacade dupFacade(dupMediator);
        dupFacade.setLogger(dupLogging);
        const std::string dupFile = "lab4_destroy.log";
        runOk(dupFacade, "set_logger file " + dupFile, "журнал гибели: file");
        runOk(dupFacade, "set_format text", "журнал гибели: text");
        runOk(dupFacade, "create swordsman at 1,1", "журнал гибели: создать атакующего");
        runOk(dupFacade, "create lightarcher at 2,1", "журнал гибели: создать цель");
        Unit* killer = dupField.unitAt({ 1, 1 });
        Unit* victim = dupField.unitAt({ 2, 1 });
        int guard = 0;
        while (victim->isAlive() && guard < 100) {
            dupField.attack(*killer, *victim);
            ++guard;
        }
        dupField.cleanupDeadUnits();
        runOk(dupFacade, "set_logger null", "журнал гибели: закрыть файл");
        const std::string dupText = readFile(dupFile);
        expect(countOccurrences(dupText, "destroyed!") == 1,
               "запись о Destroyed появляется ровно один раз (нет дублей база+поле)");
        expect(countOccurrences(dupText, "[ALERT] [COMBAT]") == 1,
               "ALERT при гибели юнита ровно один");
    }

    const LogEvent quoteEvent("2025-05-08T14:23:01", "INFO", "USER",
                              "he said \"hi\"; line1\nline2");
    const std::string jsonRecord = JsonFormatter().format(quoteEvent);
    const FlatJson parsedJson = parseFlatJson(jsonRecord);
    expect(parsedJson.ok, "JSON с кавычками/';'/переводом строки — валидный и разбирается обратно");
    expect(parsedJson.ok && parsedJson.timestamp == quoteEvent.timestamp &&
               parsedJson.level == quoteEvent.level && parsedJson.source == quoteEvent.source &&
               parsedJson.message == quoteEvent.message,
           "JSON round-trip: все поля совпадают после разбора");

    const std::string csvRecord = CsvFormatter().format(quoteEvent);
    const std::vector<std::string> csvFields = splitCsv(csvRecord);
    expect(csvFields.size() == 4, "CSV: ровно 4 поля при разбиении по ';'");
    expect(csvFields.size() == 4 && csvFields[3] == "he said \"hi\"  line1 line2",
           "CSV: ';' и перевод строки заменены на пробел, кавычки сохранены");

    GameField reprField(6, 6, 4);
    Base reprBase(reprField, 500, 4, 5, 100);
    reprBase.createUnit(infantry, true, { 1, 1 });
    Unit* exactUnit = reprField.unitAt({ 1, 1 });
    std::ostringstream exactStream;
    exactStream << *exactUnit;
    const std::string expectedUnit = "Swordsman #" + std::to_string(exactUnit->id()) +
                                     " (Infantry) at (1,1) HP=100/100 ATK=18 ARM=10";
    expect(exactStream.str() == expectedUnit,
           "operator<< Unit: точное представление с ID, типом, позицией и HP");
    exactStream.str("");
    exactStream.clear();
    exactStream << reprBase;
    expect(exactStream.str() == "Base(health=500, units=1/4, resources=100)",
           "operator<< Base: точное представление");
    const TreasureChest reprChest;
    exactStream.str("");
    exactStream.clear();
    exactStream << reprChest;
    expect(exactStream.str() == "TreasureChest [$]", "operator<< NeutralObject: точное представление");

    std::cout << "\nВсе сценарии выполнены.\n";

    // ---------------------------------------------------------------------
    if (argc > 1 && std::string(argv[1]) == "--interactive") {
        section("Сценарий 16: интерактивный режим (help — справка, quit — выход)");
        GameField loopField(10, 8, 8);
        Base loopBase(loopField, 800, 8, 10, 300);
        GameMediator loopMediator(loopField, loopBase);
        GameFacade loopFacade(loopMediator);

        std::string input;
        while (std::getline(std::cin, input)) {
            if (!input.empty() && input.back() == '\r') input.pop_back();
            if (input == "quit" || input == "exit") break;
            loopFacade.processInput(input);
        }
        std::cout << "Интерактивный режим завершён.\n";
    }

    return 0;
}
