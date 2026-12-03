//
// ecs.h - Модуль Entity Component System. Концепция Sparse Set ECS.
//
// Entity - Адрес совпадения определенных компонентов в массиве. uint64_t (uint32_t для index и uint32_t для version).
// Component - Структура данных. Собирается в большие контейнеры однотипных компонентов - ComponentsPool.
// System - Указатель на функцию обновления, который обрабатывает некоторые наборы компонентов.
//
// Сущности с айди 0 зарезервированы как невалидные.
// Максимальное количество сущностей ограничено размером uint32_t - 1.
// Максимальное количество компонетов и пулов для них ограничено uint32_t - 1. (ограничено объёмом ОЗУ).
//

#pragma once


// Подключаем:
#include <core/core.h>


// Объявление структур:
typedef struct ECS ECS;  // Entity Component System.
typedef union ECSEntity ECSEntity;  // Айди сущности.
typedef uint64_t ECSComponentID;    // Айди пула компонентов.
typedef struct ECSComponentsPool ECSComponentsPool;  // Контейнер компонентов одного типа.
typedef struct ECSRemoveCommand ECSRemoveCommand;    // Структура данных буфера команд на удаление.


// Entity Component System:
struct ECS {
    Array *pools;           // Массив пулов компонентов. Определяется по айди типа компонента.
    Array *systems;         // Массив указателей на системы.
    Array *fixed_systems;   // Массив указателей на системы с фиксированным шагом выполнения.
    Array *entity_pool;     // Пул удалённых сущностей, которые надо переиспользовать.
    Array *removebuffer;    // Буфер удаления сущностей и компонентов. Отложенное удаление.
    Array *versions;        // Актуальные версии сущностей по их index (для защиты от Double Destroy).
    uint32_t max_entities;  // Максимальное количество сущностей. Счетчик не уменьшается.
};


// Айди сущности:
union ECSEntity {
    uint64_t id;
    struct {
        uint32_t index;    // Младшие 32 бита. Позиция сущности в sparse_index в пулах компонентов. Не меняется.
        uint32_t version;  // Старшие 32 бита. Версия сущности. Меняется при переиспользовании.
    };
};


// Контейнер компонентов одного типа:
struct ECSComponentsPool {
    Array *components;    // Массив компонентов. Плотный массив без порядка. Совпадает с to_entity.
    Array *to_entity;     // Массив сущностей<->компонентов. Плотный массив без порядка. Совпадает с components.
    Array *sparse_index;  // Равен максимальному количеству сущностей. Индекс сущности даёт индекс в двух массивах выше.
    // components и to_entity должны совпадать по индексам. Удалять элементы надо в обоих массивах при помощи swap.
    // to_entity в нем индекс элемента это индекс компонента в components, а в ячейке по индексу это айди сущности.
    // array index: [|  0  |, |  1  |, |  2  |, |  3  |,  N ] <- Индекс элементов в обоих массивах.
    // components:  [|{...}|, |{...}|, |{...}|, |{...}|, ...] <- Просто массив структур данных.
    // to_entity:   [|  1  |, |  5  |, |  2  |, |  3  |, ...] <- Массив ID сущностей.
    //
    // В тоже время sparse_index устроен так:
    // array index:  [|  0  |, |  1  |, |  2  |, |  3  |,  N ] <- От 0 до макс.сущностей.
    // sparse_index: [|  3  |, |  1  |, |  0  |, |  2  |, ...] <- Ячейка содержит индекс из components и to_entity.
    // То есть мы для каждого пула создаём целый массив айдишек сущностей, где элемент равен индексу в плотных массивах.
    // Размер sparse_index обновляется лениво при использовании пула.
};


// Структура данных буфера команд на удаление:
struct ECSRemoveCommand {
    ECSEntity entity;
    ECSComponentID component_id;
};


// Создать ECS:
ECS* ECS_create(void);

// Уничтожить ECS:
void ECS_destroy(ECS **ecs);

// Создать сущность (вернёт айди):
ECSEntity ECS_entity_create(ECS *ecs);

// Уничтожить сущность:
void ECS_entity_destroy(ECS *ecs, ECSEntity entity);

// Проверить, жива ли сущность:
bool ECS_entity_is_alive(ECS *ecs, ECSEntity entity);

// Зарегистрировать компонент (вернёт айди пула компонента. Уникальная бирка для определения компонента):
ECSComponentID ECS_register_component(ECS *ecs, size_t size);

// Зарегистрировать систему:
void ECS_register_system(ECS *ecs, void (*system)(ECS *ecs));

// Зарегистрировать систему с фиксированным шагом обновления:
void ECS_register_fixed_system(ECS *ecs, void (*system)(ECS *ecs));

// Получить пул компонентов:
ECSComponentsPool* ECS_pool_get(ECS *ecs, ECSComponentID component_id);

// Добавить компонент к сущности:
void ECS_component_add(ECS *ecs, ECSEntity entity, ECSComponentID component_id, const void *initial_data);

// Получить компонент у сущности (вернёт указатель на данные компонента):
void* ECS_component_get(ECS *ecs, ECSEntity entity, ECSComponentID component_id);

// Имеет ли сущность определённый компонент:
bool ECS_component_has(ECS *ecs, ECSEntity entity, ECSComponentID component_id);

// Удалить компонент у сущности:
void ECS_component_remove(ECS *ecs, ECSEntity entity, ECSComponentID component_id);

// Выполнить очистку элементов в буфере команд на уничтожение:
void ECS_flush_removebuffer(ECS *ecs);

// Обновить системы:
void ECS_update(ECS *ecs);

// Обновить системы с фиксированным шагом:
void ECS_fixed_update(ECS *ecs);
