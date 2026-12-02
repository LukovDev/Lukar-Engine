//
// editor.c - Модуль редактора движка.
//


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>
#include <engine/engine.h>


// Регистрируем модуль:
MODULE_REGISTRY(999);  // У редактора наивысший приоритет.


static uint32_t win_id = 0;
// static ECS *ecs;

typedef struct { float x, y, z; } BenchPos;
typedef struct { float vx, vy, vz; } BenchVel;

static ECSComponentID BENCH_POS_ID = 0;
static ECSComponentID BENCH_VEL_ID = 0;

// Тестовая система движения (использует прямой доступ к плотному массиву)
static void BenchMovementSystem(ECS *ecs) {
    ECSComponentsPool *vel_pool = ECS_pool_get(ecs, BENCH_VEL_ID);
    ECSComponentsPool *pos_pool = ECS_pool_get(ecs, BENCH_POS_ID);
    if (!vel_pool || !pos_pool) return;

    BenchVel *vels = (BenchVel*)vel_pool->components->data;
    ECSEntity *owners = (ECSEntity*)vel_pool->to_entity->data;

    // Получаем прямой доступ к sparse_index пула позиций для максимальной скорости
    BenchPos *positions = (BenchPos*)pos_pool->components->data;
    uint32_t *pos_sparse = (uint32_t*)pos_pool->sparse_index->data;
    ECSEntity *pos_owners = (ECSEntity*)pos_pool->to_entity->data;
    size_t pos_sparse_len = Array_len(pos_pool->sparse_index);

    size_t len = Array_len(vel_pool->components);

    for (size_t i = 1; i < len; i++) {
        ECSEntity e = owners[i];
        if (e.index < pos_sparse_len) {
            uint32_t p_idx = pos_sparse[e.index];
            if (p_idx > 0 && pos_owners[p_idx].id == e.id) {
                positions[p_idx].x += vels[i].vx;
                positions[p_idx].y += vels[i].vy;
                positions[p_idx].z += vels[i].vz;
            }
        }
    }
}

void ECS_stress_test(size_t entity_count) {
    printf("==================================================\n");
    printf("           ECS SINGLE-THREAD BENCHMARK            \n");
    printf("==================================================\n");
    printf("Entities count: %zu\n\n", entity_count);

    ECS *ecs = ECS_create();
    BENCH_POS_ID = ECS_component_register(ecs, sizeof(BenchPos));
    BENCH_VEL_ID = ECS_component_register(ecs, sizeof(BenchVel));
    ECS_system_register(ecs, BenchMovementSystem);

    ECSEntity *entities = (ECSEntity*)mm_alloc(sizeof(ECSEntity) * entity_count);
    double t0, t1;

    // 1. Создание сущностей
    t0 = Time_monotonic();
    for (size_t i = 0; i < entity_count; i++) {
        entities[i] = ECS_entity_create(ecs);
    }
    t1 = Time_monotonic();
    printf("[1] Create entities:      %.6f sec (%.2f M ops/sec)\n",
           t1 - t0, (entity_count / (t1 - t0)) / 1e6);

    // 2. Добавление 2 компонентов каждой сущности
    t0 = Time_monotonic();
    for (size_t i = 0; i < entity_count; i++) {
        ECS_component_add(ecs, entities[i], BENCH_POS_ID, &(BenchPos){1.0f, 2.0f, 3.0f});
        ECS_component_add(ecs, entities[i], BENCH_VEL_ID, &(BenchVel){0.1f, 0.2f, 0.3f});
    }
    t1 = Time_monotonic();
    printf("[2] Add 2 components:     %.6f sec (%.2f M ops/sec)\n",
           t1 - t0, ((entity_count * 2) / (t1 - t0)) / 1e6);

    // 3. Обновление системы (10 кадров)
    size_t frames = 10;
    t0 = Time_monotonic();
    for (size_t f = 0; f < frames; f++) {
        ECS_update(ecs);
    }
    t1 = Time_monotonic();
    double update_time = (t1 - t0) / frames;
    printf("[3] ECS_update (avg/frame): %.6f sec (%.2f M entities/sec)\n",
           update_time, (entity_count / update_time) / 1e6);

    // 4. Удаление половины сущностей (проверка swap_remove)
    size_t half = entity_count / 2;
    t0 = Time_monotonic();
    for (size_t i = 0; i < half; i++) {
        ECS_entity_destroy(ecs, entities[i]);
    }
    ECS_flush_removebuffer(ecs);
    t1 = Time_monotonic();
    printf("[4] Destroy 50%% entities: %.6f sec (%.2f M ops/sec)\n",
           t1 - t0, (half / (t1 - t0)) / 1e6);

    // 5. Повторное создание (проверка entity_pool и версий)
    t0 = Time_monotonic();
    for (size_t i = 0; i < half; i++) {
        entities[i] = ECS_entity_create(ecs);
        ECS_component_add(ecs, entities[i], BENCH_POS_ID, &(BenchPos){0});
    }
    t1 = Time_monotonic();
    printf("[5] Respawn from pool:    %.6f sec (%.2f M ops/sec)\n",
           t1 - t0, (half / (t1 - t0)) / 1e6);

    printf("==================================================\n");

    mm_free(entities);
    ECS_destroy(&ecs);
}

// Вызывается один раз при запуске движка:
static void start(void) {
    log_msg("EDITOR start func!\n");
    Window *window = Engine_create_window();
    Window_set_visible(window, false);
    Window_open(window);
    win_id = window->vars.id;
    Window_set_title(window, "Lukar Engine | Editor");
    Window_set_visible(window, true);

    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    ECS_stress_test(1'000'000);
    // ecs = ECS_create();
    // VELOCITY_ID = ECS_component_register(ecs, sizeof(Velocity));
    // POSITION_ID = ECS_component_register(ecs, sizeof(Position));
    // ECS_system_register(ecs, MovementSystem);
    // ECSEntity entity = ECS_entity_create(ecs);
    // ECS_component_add(ecs, entity, VELOCITY_ID, &(Velocity){10.0f, 12.0f, 32.0f});
    // ECS_component_add(ecs, entity, POSITION_ID, &(Position){10.0f, 12.0f, 32.0f});
}


// Вызывается в цикле:
static void update(void) {
    // log_msg("EDITOR update func!\n");
    Window *window = Engine_get_window_by_id(win_id);
    if (window) {
        if (Input_get_key_down(window)[K_f]) Window_set_fullscreen(window, !Window_get_fullscreen(window));
        if (Input_get_key_down(window)[K_c]) Window_close(window);
        // ECS_update(ecs);
    }
}


// Вызывается при закрытии движка:
static void destroy(void) {
    log_msg("EDITOR destroy func!\n");
    // ECS_destroy(&ecs);
}
