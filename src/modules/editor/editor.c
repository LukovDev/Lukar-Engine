//
// editor.c - Модуль редактора движка.
//


// Подключаем:
#include <core/core.h>
#include <engine/engine.h>


// Регистрируем модуль:
MODULE_REGISTRY(999);  // У редактора наивысший приоритет.


static uint32_t win_id = 0;


/*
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
            log_msg("x: %.2f, y: %.2f\n", pos->x, pos->y);
        }
    }
}
*/


// Вызывается на этапе загрузки движка:
static void entry(void) {
    log_msg("EDITOR entry func!\n");
    g_Renderer.driver = RENDERER_VULKAN;
    g_Renderer.debug = true;
    Engine_set_target_fps(60.0);
}


// Вызывается перед главным циклом:
static void start(void) {
    log_msg("EDITOR start func!\n");
    Window *window = Engine_create_window();
    Window_set_visible(window, false);
    Window_open(window);
    win_id = window->vars.id;
    Window_set_title(window, "Lukar Engine | Editor");
    Window_set_visible(window, true);
}


// Вызывается в главном цикле:
static void update(void) {
    // log_msg("EDITOR update func!\n");
    Window *window = Engine_get_window_by_id(win_id);
    if (window) {
        if (Input_get_key_down(window)[K_f]) Window_set_fullscreen(window, !Window_get_fullscreen(window));
        if (Input_get_key_down(window)[K_c]) Window_close(window);

        // 4. Получаем буфер команд для текущего кадра
        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(g_Renderer.device);
        if (!cmd) {
            log_msg("SDL_AcquireGPUCommandBuffer: %s\n", SDL_GetError());
        }

        // 5. Запрашиваем текстуру swapchain окна
        SDL_GPUTexture* swapchain_tex = NULL;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window->vars.app, &swapchain_tex, NULL, NULL)) {
            log_msg("SDL_WaitAndAcquireGPUSwapchainTexture: %s\n", SDL_GetError());
            SDL_CancelGPUCommandBuffer(cmd);
        }

        // Текстура может быть NULL, если окно свёрнуто
        if (swapchain_tex != NULL) {
            SDL_GPUColorTargetInfo color_target = { 0 };
            color_target.texture = swapchain_tex;
            color_target.clear_color = (SDL_FColor){ 0.12f, 0.18f, 0.28f, 1.0f };
            color_target.load_op = SDL_GPU_LOADOP_CLEAR;
            color_target.store_op = SDL_GPU_STOREOP_STORE;

            // Начинаем и сразу завершаем проход рендеринга для очистки экрана
            SDL_GPURenderPass* render_pass = SDL_BeginGPURenderPass(cmd, &color_target, 1, NULL);
            SDL_EndGPURenderPass(render_pass);
        }

        // 6. Отправляем команды на выполнение
        SDL_SubmitGPUCommandBuffer(cmd);
    }
    // log_msg("FPS: %.2f\n", Engine_get_fps());
}


// Вызывается после главного цикла:
static void destroy(void) {
    log_msg("EDITOR destroy func!\n");
}
