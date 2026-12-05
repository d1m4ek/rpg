#include <iostream>
#include <memory>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "Base.h"
#include "GameField.h"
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

int main() {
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

    std::cout << "\nВсе сценарии выполнены.\n";
    return 0;
}
