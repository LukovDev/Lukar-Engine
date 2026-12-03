//
// ecs.c - Модуль Entity Component System. Концепция Sparse Set ECS.
//
// Entity - Адрес совпадения определенных компонентов в массиве. uint64_t (uint32_t для index и uint32_t для version).
// Component - Структура данных. Собирается в большие контейнеры однотипных компонентов - ComponentsPool.
// System - Указатель на функцию обновления, который обрабатывает некоторые наборы компонентов.
//
// Сущности с айди 0 зарезервированы как невалидные.
// Максимальное количество сущностей ограничено размером uint32_t - 1.
// Максимальное количество компонетов и пулов для них ограничено uint32_t - 1. (ограничено объёмом ОЗУ).
//


// Подключаем:
#include <core/core.h>
#include "ecs.h"


// Тип указателя на функцию системы для удобного извлечения из Array:
typedef void (*ECSSystemFn)(ECS *ecs);


// Константы:
static const size_t _INIT_ARRAY_SIZE_ = 1'048'576;  // 1 млн элементов для всего, что связано с сущностями.


// Лениво расширяем sparse_index пула до актуального max_entities:
static void _pool_ensure_sparse_(ECSComponentsPool *pool, size_t target_len) {
    if (!pool || Array_len(pool->sparse_index) >= target_len) return;
    Array_resize(pool->sparse_index, target_len);
}


// Удалить компонент:
static void _remove_component_(ECS *ecs, ECSEntity entity, ECSComponentID component_id) {
    if (!ecs || !entity.index || !component_id) return;

    ECSComponentsPool *pool = ECS_pool_get(ecs, component_id);
    if (!pool || entity.index >= Array_len(pool->sparse_index)) return;

    uint32_t *sparse = (uint32_t*)pool->sparse_index->data;
    uint32_t dense_idx = sparse[entity.index];  // Получаем индекс в массивах пула.
    if (!dense_idx) return;  // Если индекс плотных массивов равен нулю, значит компонента нет.

    // Проверяем, что компонент принадлежит именно этой версии сущности:
    ECSEntity owner = ((ECSEntity*)pool->to_entity->data)[(size_t)dense_idx];
    if (owner.id != entity.id) return;  // Если айди сущностей не совпадают, компонента у сущности нет.

    size_t last_dense_idx = Array_len(pool->components) - 1;

    // Если удаляем не последний элемент, обновляем sparse_index для переехавшей сущности:
    if ((size_t)dense_idx != last_dense_idx) {
        ECSEntity moved_entity = ((ECSEntity*)pool->to_entity->data)[last_dense_idx];
        sparse[moved_entity.index] = dense_idx;
    }

    // Удаляем из обоих плотных массивов через swap за O(1):
    Array_remove_swap(pool->components, (size_t)dense_idx, nullptr);
    Array_remove_swap(pool->to_entity, (size_t)dense_idx, nullptr);
    sparse[entity.index] = 0;  // Помечаем индекс как отсутствие компонента у сущности.
}


// Удалить сущность:
static void _remove_entity_(ECS *ecs, ECSEntity entity) {
    if (!ecs || !entity.index) return;

    // Защита от Double Destroy: проверяем, что эта версия сущности ещё жива:
    if (entity.index >= Array_len(ecs->versions)) return;
    uint32_t *versions = (uint32_t*)ecs->versions->data;
    if (versions[entity.index] != entity.version) return;

    // Удаляем все компоненты этой сущности из всех зарегистрированных пулов:
    size_t len = Array_len(ecs->pools);
    for (size_t i = 1; i < len; i++) {  // Начинаем с 1 потому что ноль резервируется.
        _remove_component_(ecs, entity, (ECSComponentID)i);
    }

    // Увеличиваем версию и добавляем в пул сущностей:
    entity.version++;
    versions[entity.index] = entity.version;
    Array_push(ecs->entity_pool, &entity);
}


// Создать ECS:
ECS* ECS_create(void) {
    ECS *ecs = (ECS*)mm_alloc(sizeof(ECS));

    // Заполняем поля:
    ecs->pools = Array_create(sizeof(ECSComponentsPool), ARRAY_DEFAULT_CAPACITY);
    ecs->systems = Array_create(sizeof(ECSSystemFn), ARRAY_DEFAULT_CAPACITY);
    ecs->fixed_systems = Array_create(sizeof(ECSSystemFn), ARRAY_DEFAULT_CAPACITY);
    ecs->entity_pool = Array_create(sizeof(ECSEntity), _INIT_ARRAY_SIZE_);
    ecs->removebuffer = Array_create(sizeof(ECSRemoveCommand), _INIT_ARRAY_SIZE_);
    ecs->versions = Array_create(sizeof(uint32_t), _INIT_ARRAY_SIZE_);
    ecs->max_entities = 1;  // Счетчик который никогда не уменьшается. Сущность 0 зарезервирована как несуществующая.

    // Резервируем ноль:
    Array_push(ecs->pools, &(ECSComponentsPool){0});
    Array_push(ecs->versions, &(uint32_t){0});
    return ecs;
}


// Уничтожить ECS:
void ECS_destroy(ECS **ecs) {
    if (!ecs || !*ecs) return;

    // Освобождаем поля:
    size_t len = Array_len((*ecs)->pools);
    for (size_t i = 1; i < len; i++) {  // Начинаем с 1 потому что ноль резервируется.
        ECSComponentsPool *pool = ECS_pool_get(*ecs, i);
        if (!pool) continue;
        Array_destroy(&pool->components);
        Array_destroy(&pool->to_entity);
        Array_destroy(&pool->sparse_index);
    }
    Array_destroy(&(*ecs)->pools);
    Array_destroy(&(*ecs)->systems);
    Array_destroy(&(*ecs)->fixed_systems);
    Array_destroy(&(*ecs)->entity_pool);
    Array_destroy(&(*ecs)->removebuffer);
    Array_destroy(&(*ecs)->versions);

    mm_free(*ecs);
    *ecs = nullptr;
}


// Создать сущность (вернёт айди):
ECSEntity ECS_entity_create(ECS *ecs) {
    if (!ecs) return (ECSEntity){0};

    ECSEntity entity = {0};

    // Если в пуле есть освободившиеся сущности, берём оттуда (версия уже повышена при удалении):
    if (Array_len(ecs->entity_pool) > 0) {
        Array_pop(ecs->entity_pool, &entity);
        return entity;
    }

    // Иначе создаём новую сущность и увеличиваем счётчик:
    if (ecs->max_entities >= UINT32_MAX) return (ECSEntity){0};
    entity.index = ecs->max_entities++;
    // entity.version = 0;  // Убрано потому что структура уже обнулена.
    Array_push(ecs->versions, &(uint32_t){0});
    return entity;
}


// Уничтожить сущность:
void ECS_entity_destroy(ECS *ecs, ECSEntity entity) {
    if (!ecs || !entity.index) return;
    Array_push(ecs->removebuffer, &(ECSRemoveCommand){
        .entity=entity, .component_id=0
    });
}


// Проверить, жива ли сущность:
bool ECS_entity_is_alive(ECS *ecs, ECSEntity entity) {
    if (!ecs || !entity.index || entity.index >= Array_len(ecs->versions)) return false;
    uint32_t *versions = (uint32_t*)ecs->versions->data;
    return versions[entity.index] == entity.version;
}


// Зарегистрировать компонент (вернёт айди пула компонента. Уникальная бирка для определения компонента):
ECSComponentID ECS_register_component(ECS *ecs, size_t size) {
    if (!ecs || !size) return 0;

    ECSComponentsPool pool = {0};

    pool.components = Array_create(size, ARRAY_DEFAULT_CAPACITY);
    pool.to_entity = Array_create(sizeof(ECSEntity), ARRAY_DEFAULT_CAPACITY);

    size_t cap = ecs->max_entities > 0 ? ecs->max_entities : _INIT_ARRAY_SIZE_;
    pool.sparse_index = Array_create(sizeof(uint32_t), cap);

    // Инициализируем sparse_index до текущего количества сущностей:
    _pool_ensure_sparse_(&pool, ecs->max_entities);

    // Резервируем ноль:
    Array_push(pool.components, nullptr);
    Array_push(pool.to_entity, &(ECSEntity){0});

    ECSComponentID component_id = (ECSComponentID)Array_len(ecs->pools);
    Array_push(ecs->pools, &pool);
    return component_id;
}


// Зарегистрировать систему:
void ECS_register_system(ECS *ecs, void (*system)(ECS *ecs)) {
    if (!ecs || !system) return;
    Array_push(ecs->systems, &system);
}


// Зарегистрировать систему с фиксированным шагом обновления:
void ECS_register_fixed_system(ECS *ecs, void (*system)(ECS *ecs)) {
    if (!ecs || !system) return;
    Array_push(ecs->fixed_systems, &system);
}


// Получить пул компонентов:
ECSComponentsPool* ECS_pool_get(ECS *ecs, ECSComponentID component_id) {
    if (!ecs || !component_id || component_id >= Array_len(ecs->pools)) return nullptr;
    return &((ECSComponentsPool*)ecs->pools->data)[(size_t)component_id];
}


// Добавить компонент к сущности:
void ECS_component_add(ECS *ecs, ECSEntity entity, ECSComponentID component_id, const void *initial_data) {
    // Не даём мёртвым сущностям добавлять или перезаписывать компоненты:
    if (!ECS_entity_is_alive(ecs, entity)) return;

    ECSComponentsPool *pool = ECS_pool_get(ecs, component_id);
    if (!pool) return;  // Пула компонента не существует. Добавлять компонент некуда.

    // Лениво расширяем sparse_index до актуального max_entities:
    _pool_ensure_sparse_(pool, ecs->max_entities);

    uint32_t *sparse = (uint32_t*)pool->sparse_index->data;
    uint32_t dense_idx = sparse[entity.index];

    // Если ячейка уже занята:
    if (dense_idx > 0) {
        void *addr = (char*)pool->components->data + ((size_t)dense_idx * pool->components->item_size);
        if (initial_data) {
            memcpy(addr, initial_data, pool->components->item_size);
        } else {
            memset(addr, 0, pool->components->item_size);
        }
        return;
    }

    // Если компонента ещё нет, добавляем в конец плотных массивов:
    uint32_t new_dense_idx = (uint32_t)Array_len(pool->components);

    Array_push(pool->components, initial_data);
    Array_push(pool->to_entity, &entity);
    sparse[entity.index] = new_dense_idx;
}


// Получить компонент у сущности (вернёт указатель на данные компонента):
void* ECS_component_get(ECS *ecs, ECSEntity entity, ECSComponentID component_id) {
    if (!ecs || !entity.index) return nullptr;

    ECSComponentsPool *pool = ECS_pool_get(ecs, component_id);
    if (!pool || entity.index >= Array_len(pool->sparse_index)) return nullptr;

    uint32_t *sparse = (uint32_t*)pool->sparse_index->data;
    uint32_t dense_idx = sparse[entity.index];
    if (!dense_idx) return nullptr;

    // Проверяем совпадение полной 64-битной сущности (индекс + версия):
    ECSEntity owner = ((ECSEntity*)pool->to_entity->data)[(size_t)dense_idx];
    if (owner.id != entity.id) return nullptr;

    return (char*)pool->components->data + ((size_t)dense_idx * pool->components->item_size);
}


// Имеет ли сущность определённый компонент:
bool ECS_component_has(ECS *ecs, ECSEntity entity, ECSComponentID component_id) {
    return ECS_component_get(ecs, entity, component_id) != nullptr;
}


// Удалить компонент у сущности:
void ECS_component_remove(ECS *ecs, ECSEntity entity, ECSComponentID component_id) {
    if (!ecs || !entity.index || !component_id) return;
    Array_push(ecs->removebuffer, &(ECSRemoveCommand){
        .entity=entity, .component_id=component_id
    });
}


// Выполнить очистку элементов в буфере команд на уничтожение:
void ECS_flush_removebuffer(ECS *ecs) {
    if (!ecs) return;
    size_t len = Array_len(ecs->removebuffer);
    if (len > 0) {
        ECSRemoveCommand *cmds = (ECSRemoveCommand*)ecs->removebuffer->data;
        for (size_t i = 0; i < len; i++) {
            ECSRemoveCommand cmd = cmds[i];
            if (cmd.component_id && cmd.entity.index) _remove_component_(ecs, cmd.entity, cmd.component_id);
            else if (cmd.entity.index) _remove_entity_(ecs, cmd.entity);
        }
    }
    ecs->removebuffer->len = 0;
}


// Обновить системы:
void ECS_update(ECS *ecs) {
    if (!ecs) return;

    size_t len = Array_len(ecs->systems);
    ECSSystemFn *systems = (ECSSystemFn*)ecs->systems->data;
    for (size_t i = 0; i < len; i++) {
        ECSSystemFn sys = systems[i];
        if (sys) sys(ecs);
    }

    // Обрабатываем буфер удаления:
    ECS_flush_removebuffer(ecs);
}


// Обновить системы с фиксированным шагом:
void ECS_fixed_update(ECS *ecs) {
    if (!ecs) return;

    size_t len = Array_len(ecs->fixed_systems);
    ECSSystemFn *systems = (ECSSystemFn*)ecs->fixed_systems->data;
    for (size_t i = 0; i < len; i++) {
        ECSSystemFn sys = systems[i];
        if (sys) sys(ecs);
    }

    // Обрабатываем буфер удаления:
    ECS_flush_removebuffer(ecs);
}
