#pragma once
#include <ctime>

// События юнита. Подписка — это наблюдение: база не хранит копий юнитов,
// она только получает уведомления и ведёт учёт по идентификаторам.
enum class EventType {
    Created,         // юнит добавлен на поле
    Damaged,         // юнит получил урон
    Destroyed,       // юнит погиб (переход в мёртвое состояние)
    Removed,         // юнит принудительно убран с поля (не гибель)
    ResourceGained   // юнит собрал ресурсы
};

struct UnitEvent {
    EventType type;
    int unitId;
    int damage = 0;   // для Damaged
    int amount = 0;   // для ResourceGained
    std::time_t timestamp;

    UnitEvent(EventType eventType, int id, int dmg = 0, int amt = 0)
        : type(eventType), unitId(id), damage(dmg), amount(amt), timestamp(std::time(nullptr)) {
    }
};

class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onUnitEvent(const UnitEvent& event) = 0;
};

class IObservable {
public:
    virtual ~IObservable() = default;
    virtual void subscribe(IObserver* observer) = 0;
    virtual void unsubscribe(IObserver* observer) = 0;
    virtual void notify(const UnitEvent& event) = 0;
};
