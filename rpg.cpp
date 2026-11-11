#include <iostream>
#include <memory>
#include "GameField.h"
#include "UnitFactory.h"

int main() {
    std::setlocale(LC_ALL, "Russian");
    std::cout << "=== 1. Создание поля и фабрик ===" << std::endl;
    // Создаем поле 15x10 с максимумом 20 юнитов
    GameField field(15, 10, 20);

    // Создаем фабрики (Паттерн "Фабричный метод")
    InfantryFactory infFactory;
    ArcherFactory archFactory;
    CavalryFactory cavFactory;

    std::cout << "=== 2. Добавление юнитов через фабрики ===" << std::endl;
    // Добавляем юнитов. Каждый тип создается своей фабрикой.
    field.addUnit(infFactory.createUnit(UnitType::Swordsman, { 2, 1 }));
    field.addUnit(infFactory.createUnit(UnitType::Spearman, { 4, 2 }));
    field.addUnit(archFactory.createUnit(UnitType::LightArcher, { 6, 3 }));
    field.addUnit(archFactory.createUnit(UnitType::HeavyArcher, { 8, 4 }));
    field.addUnit(cavFactory.createUnit(UnitType::Cataphract, { 10, 5 }));
    field.addUnit(cavFactory.createUnit(UnitType::HorseArcher, { 12, 6 }));

    std::cout << "\n--- Отрисовка поля (метод draw) ---" << std::endl;
    field.draw(std::cout);

    std::cout << "\n=== 3. Демонстрация работы Итератора ===" << std::endl;
    std::cout << "Обход всех юнитов (независимо от их координат):" << std::endl;
    // Range-based for использует наш собственный GameField::Iterator
    for (Unit& u : field) {
        u.print(std::cout);
        std::cout << "\n";
    }

    std::cout << "\n=== 4. Глубокое копирование поля (Copy Constructor) ===" << std::endl;
    GameField copyField = field; // Вызывается конструктор копирования

    // Удаляем одного юнита из копии по индексу
    copyField.removeUnitAt(0); // Удаляем Swordsman

    std::cout << "Юнитов в оригинале: " << field.unitCount() << std::endl;
    std::cout << "Юнитов в копии:     " << copyField.unitCount() << std::endl;
    std::cout << "Проверяем оригинал (там все еще 6 юнитов):" << std::endl;
    field.draw(std::cout);

    std::cout << "\n=== 5. Move-семантика (Move Constructor) ===" << std::endl;
    GameField movedField = std::move(copyField); // Вызывается конструктор перемещения

    std::cout << "Юнитов в перемещенном поле: " << movedField.unitCount() << std::endl;
    std::cout << "Юнитов в источнике (должно быть 0): " << copyField.unitCount() << std::endl;

    std::cout << "\n=== 6. Бой и перемещение юнитов ===" << std::endl;
    // Находим юнитов по координатам
    Unit* attacker = field.unitAt(Position{ 4, 2 }); // Spearman
    Unit* target = field.unitAt(Position{ 6, 3 }); // LightArcher

    if (attacker && target) {
        std::cout << "До атаки: " << target->name() << " HP=" << target->health().value() << std::endl;
        attacker->attackTarget(*target);
        std::cout << "После атаки: " << target->name() << " HP=" << target->health().value() << std::endl;
    }

    // Перемещаем катафракта из (10,5) в (14,8)
    Unit* movingUnit = field.unitAt(Position{ 10, 5 });
    if (movingUnit) {
        field.moveUnit(movingUnit, { 14, 8 });
        std::cout << movingUnit->name() << " перемещен в (14, 8)" << std::endl;
    }

    std::cout << "\n--- Итоговая отрисовка поля ---" << std::endl;
    field.draw(std::cout);

    return 0;
}