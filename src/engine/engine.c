//
// engine.c - Главный модуль движка. Создаёт основной цикл программы и организует работу систем.
//


// Подключаем:
#include <core/core.h>
#include "graphics/graphics.h"
#include "ecs.h"
#include "module.h"
#include "node.h"
#include "engine.h"


// Глобальные переменные:
Engine g_Engine = {};


// Локальные переменные:
static bool _engine_init_ = false;  // Флаг состояния инициализации движка.


// Обработать инициализацию:
static void _handle_init_(void) {
    if (_engine_init_) return;

    // Инициализируем структуру движка:
    g_Engine.running = true;
    g_Engine.start_time = 0;
    g_Engine.target_fps = 60;
    g_Engine.dtime = 0.0;
    g_Engine.window_pool = Array_create(sizeof(Window*), 256);
    mtx_init(&g_Engine.window_pool_mutex, mtx_plain);
    g_Engine.ecs = ECS_create();

    // Инициализируем сабмодули (после движка, ибо сабмодули могут использовать поля движка):
    graphics_init();

    _engine_init_ = true;
    Module_sort();  // Сортируем модули по приоритету.
}


// Обработать закрытие:
static void _handle_exit_(void) {
    if (!_engine_init_) return;

    // Уничтожаем все окна:
    size_t len = Array_len(g_Engine.window_pool);
    for (size_t i = 0; i < len; i++) {
        Window *window = Engine_get_window(i);
        Window_destroy(&window);
    }

    // Освобождаем сабмодули (перед движком, ибо сабмодули могут использовать поля движка):
    graphics_destroy();

    // Освобождаем память:
    Array_destroy(&g_Engine.window_pool);
    mtx_destroy(&g_Engine.window_pool_mutex);
    ECS_destroy(&g_Engine.ecs);

    // Обнуляем структуру движка:
    g_Engine = (Engine){};
    _engine_init_ = false;
}


// Обработать события:
static void _handle_events_(void) {
    if (!_engine_init_ || !g_Engine.window_pool) return;

    // Очищаем системы ввода окон перед обработкой событий:
    mtx_lock(&g_Engine.window_pool_mutex);
    size_t len = Array_len(g_Engine.window_pool);
    for (size_t i = 0; i < len; i++) {
        Input_clear(Engine_get_window(i));  // Очищает межкадровые состояния системы ввода у окна.
    }
    mtx_unlock(&g_Engine.window_pool_mutex);

    // Обрабатываем события SDL:
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // Событие закрытия программы:
        if (event.type == SDL_EVENT_QUIT) {
            Engine_exit();
        }

        // Обрабатываем события для каждого из окон:
        mtx_lock(&g_Engine.window_pool_mutex);
        size_t len = Array_len(g_Engine.window_pool);
        for (size_t i = 0; i < len; i++) {
            Window_handle_event(Engine_get_window(i), &event);
        }
        mtx_unlock(&g_Engine.window_pool_mutex);
    }

    // Обрабатываем закрытие окон (важно обработать closing флаг!):
    mtx_lock(&g_Engine.window_pool_mutex);
    for (size_t i = Array_len(g_Engine.window_pool); i > 0; i--) {
        size_t idx = i - 1;
        Window *window = Engine_get_window(idx);
        if (window && window->vars.closing) {
            Window_destroy(&window);
            Array_remove(g_Engine.window_pool, idx, nullptr);
        }
    }
    mtx_unlock(&g_Engine.window_pool_mutex);
}


// Главный цикл программы:
static void _mainloop_(void) {
    if (!_engine_init_) return;

    // Сохраняем начало от старта движка в тиках:
    g_Engine.start_time = Time_ticks();

    // Запускаем модули:
    Module_start();

    const double FIXED_DT = 1.0 / 60.0;
    g_Engine.dtime = FIXED_DT;
    double accumulator = 0.0;

    // Главный цикл:
    while (g_Engine.running) {
        uint64_t frame_start = Time_ticks();

        if (g_Engine.dtime > 0.25) g_Engine.dtime = 0.25;  // Защита от скачков.
        accumulator += g_Engine.dtime;

        // Обрабатываем события:
        _handle_events_();

        // Фиксированное обновление:
        while (accumulator >= FIXED_DT) {
            Module_fixed_update();
            ECS_fixed_update(g_Engine.ecs);
            accumulator -= FIXED_DT;
        }

        // Обычное обновление:
        Module_update();
        ECS_update(g_Engine.ecs);

        // Задержка главного цикла:
        if (g_Engine.target_fps > 0) {
            double target = 1.0 / (double)g_Engine.target_fps;
            double elapsed;  // Сколько прошло времени с начала кадра в секундах.
            do {
                elapsed = Time_time(frame_start);
                if (target - elapsed > 0.002) {  // По 2 мс ожидание:
                    Time_sleep_ns(1'000'000);  // Задержка 1 мс + затраты на тайминги ос примерно >1 мс.
                } else {
                    Time_cpu_pause();
                }
            } while (elapsed < target);  // Цикл ожидания тайминга до нужного времени.
        }
        g_Engine.dtime = Time_time(frame_start);
    }

    // Уничтожаем модули:
    Module_destroy();
}


// Точка входа в движок:
void Engine_entry(void) {
    _handle_init_();  // Инициализируем движок.
    _mainloop_();     // Запускаем главный цикл.
    _handle_exit_();  // Освобождаем ресурсы движка.
}


// Закрыть движок:
void Engine_exit(void) {
    if (!_engine_init_) return;
    g_Engine.running = false;
}


// Получить время со старта движка в секундах:
double Engine_get_time(void) {
    if (!_engine_init_) return 0.0;
    return Time_time(g_Engine.start_time);
}


// Получить время со старта движка в миллисекундах:
double Engine_get_time_ms(void) {
    if (!_engine_init_) return 0.0;
    return Time_time_ms(g_Engine.start_time);
}


// Получить время со старта движка в наносекундах:
double Engine_get_time_ns(void) {
    if (!_engine_init_) return 0.0;
    return Time_time_ns(g_Engine.start_time);
}


// Создать окно (после создание необходимо его открыть через Window_open):
Window* Engine_create_window(void) {
    if (!_engine_init_ || !g_Engine.window_pool) return nullptr;
    mtx_lock(&g_Engine.window_pool_mutex);
    Window *window = Window_create();
    Array_push(g_Engine.window_pool, &window);
    mtx_unlock(&g_Engine.window_pool_mutex);
    return window;
}


// Уничтожить окно:
void Engine_destroy_window(uint32_t id) {
    if (!_engine_init_ || !g_Engine.window_pool) return;

    // Линейный поиск. Окон все равно будет не так много, так что не страшно:
    mtx_lock(&g_Engine.window_pool_mutex);
    for (size_t i = 0; i < Array_len(g_Engine.window_pool); i++) {
        Window *window = Engine_get_window(i);
        if (!window) continue;
        if (window->vars.id == id) {
            Window_destroy(&window);
            Array_remove(g_Engine.window_pool, i, nullptr);
            break;
        }
    }
    mtx_unlock(&g_Engine.window_pool_mutex);
}


// Получить окно по индексу в пуле:
Window* Engine_get_window(size_t index) {
    if (!_engine_init_ || !g_Engine.window_pool) return nullptr;
    return (Window*)Array_get_ptr(g_Engine.window_pool, index);
}


// Получить окно по его айди:
Window* Engine_get_window_by_id(uint32_t id) {
    if (!_engine_init_ || !g_Engine.window_pool) return nullptr;

    // Линейный поиск. Окон все равно будет не так много, так что не страшно:
    mtx_lock(&g_Engine.window_pool_mutex);
    size_t len = Array_len(g_Engine.window_pool);
    for (size_t i = 0; i < len; i++) {
        Window *window = Engine_get_window(i);
        if (window->vars.id == id) {
            mtx_unlock(&g_Engine.window_pool_mutex);
            return window;
        }
    }
    mtx_unlock(&g_Engine.window_pool_mutex);
    return nullptr;
}
