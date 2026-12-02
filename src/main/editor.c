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
static ECS *ecs;

static ECSComponentID VELOCITY_ID = 0;
static ECSComponentID POSITION_ID = 0;


typedef struct Velocity {
    float x, y, z;
} Velocity;


typedef struct Position {
    float x, y, z;
} Position;


void MovementSystem(ECS *ecs) {
    ECSComponentsPool *vel_pool = ECS_pool_get(ecs, VELOCITY_ID);
    ECSComponentsPool *pos_pool = ECS_pool_get(ecs, POSITION_ID);
    if (!vel_pool || !pos_pool) return;

    Velocity *vels = (Velocity*)vel_pool->components->data;
    ECSEntity *owners = (ECSEntity*)vel_pool->to_entity->data;
    size_t len = Array_len(vel_pool->components);

    // Идём строго с 1, так как 0 зарезервирован:
    for (size_t i = 1; i < len; i++) {
        Position *pos = (Position*)ECS_component_get(ecs, owners[i], POSITION_ID);
        if (pos) {
            pos->x += vels[i].x;
            pos->y += vels[i].y;
            log_msg("x: %g, y: %g\n", pos->x, pos->y);
        }
    }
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

    ecs = ECS_create();
    VELOCITY_ID = ECS_component_register(ecs, sizeof(Velocity));
    POSITION_ID = ECS_component_register(ecs, sizeof(Position));
    ECS_system_register(ecs, MovementSystem);
    ECSEntity entity = ECS_entity_create(ecs);
    ECS_component_add(ecs, entity, VELOCITY_ID, &(Velocity){10.0f, 12.0f, 32.0f});
    ECS_component_add(ecs, entity, POSITION_ID, &(Position){10.0f, 12.0f, 32.0f});
}


// Вызывается в цикле:
static void update(void) {
    // log_msg("EDITOR update func!\n");
    Window *window = Engine_get_window_by_id(win_id);
    if (window) {
        if (Input_get_key_down(window)[K_f]) Window_set_fullscreen(window, !Window_get_fullscreen(window));
        if (Input_get_key_down(window)[K_c]) Window_close(window);
        //
        ECS_update(ecs);
    }
}


// Вызывается при закрытии движка:
static void destroy(void) {
    log_msg("EDITOR destroy func!\n");
    ECS_destroy(&ecs);
}
