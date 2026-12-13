#include <iostream>
#include <memory>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "Base.h"
#include "GameFacade.h"
#include "GameField.h"
#include "GameMediator.h"
#include "UnitFactory.h"

namespace {

void section(const std::string& title) {
    std::cout << "\n=== " << title << " ===\n";
}

void expect(bool condition, const std::string& text) {
    std::cout << (condition ? "[OK]   " : "[FAIL] ") << text << "\n";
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

    std::cout << "\nВсе сценарии выполнены.\n";

    // ---------------------------------------------------------------------
    if (argc > 1 && std::string(argv[1]) == "--interactive") {
        section("Сценарий 10: интерактивный режим (help — справка, quit — выход)");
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
