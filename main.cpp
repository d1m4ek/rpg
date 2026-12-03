#include <iostream>
#include <memory>
#include "GameField.h"
#include "UnitFactory.h"
#include "Base.h"

int main() {
    setlocale(LC_ALL, "Russian");
    GameField field(15, 10, 20);
    // Принудительно расставим ландшафт для демонстрации
    for (int x = 0; x < 15; x++) {
        field.placeTerrain(x, 5, std::make_shared<Swamp>()); // Полоса болота
        field.placeTerrain(x, 6, std::make_shared<Forest>()); // Полоса леса
    }

    field.placeObject(2, 2, std::make_shared<Trap>());
    field.placeObject(5, 5, std::make_shared<EnergySource>());
    field.placeObject(10, 2, std::make_shared<Altar>());
    field.placeObject(12, 8, std::make_shared<TreasureChest>());

    Base myBase(field, 1000, 3, 10, 500);
    InfantryFactory infFactory;
    ArcherFactory archFactory;

    std::cout << "=== Сценарий 1: Создание юнитов через базу ===" << std::endl;
    myBase.createUnit(infFactory, true, { 1, 1 });   // Мечник
    myBase.createUnit(archFactory, true, { 13, 1 }); // Лучник
    field.draw(std::cout);

    std::cout << "\n=== Сценарий 2: Перемещение по ландшафту (Proxy) ===" << std::endl;
    Unit* swordsman = field.unitAt(Position{ 1, 1 });
    if (swordsman) {
        std::cout << "Мечник идет на болото (5,5)..." << std::endl;
        field.moveUnit(swordsman, { 5, 5 }); // Прокси проверит проходимость и пропустит
        std::cout << "Мечник зашел на Источник, лечится." << std::endl;
        field.interactWithObject(swordsman, { 5, 5 });
    }

    std::cout << "\n=== Сценарий 3: Стратегия и объекты ===" << std::endl;
    Unit* archer = field.unitAt(Position{ 13, 1 });
    if (archer) {
        std::cout << "Лучник идет к Алтарю..." << std::endl;
        field.moveUnit(archer, { 10, 2 });
        field.interactWithObject(archer, { 10, 2 });
    }

    std::cout << "\n=== Сценарий 4: Копирование и обход (Лаба №1) ===" << std::endl;
    GameField copy = field; // Глубокое копирование
    std::cout << "Скопированное поле, обход итератором:" << std::endl;
    for (Unit& u : copy) {
        u.print(std::cout);
        std::cout << "\n";
    }

    std::cout << "\n=== Сценарий 5: Бой и Observer ===" << std::endl;
    if (swordsman && archer) {
        std::cout << "Мечник атакует лучника!" << std::endl;
        while (archer->isAlive()) {
            swordsman->attackTarget(*archer);
        }
    }

    field.cleanupDeadUnits();

    std::cout << "\n=== Финальное поле ===" << std::endl;
    field.draw(std::cout);

    return 0;
}