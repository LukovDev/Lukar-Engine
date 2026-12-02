//
// engine.c - Главный модуль движка. Создаёт основной цикл программы и организует работу систем.
//


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>
#include "module.h"
#include "engine.h"


// Глобальные переменные:
Engine g_Engine = {};


// Локальные переменные:
static bool _engine_init_ = false;


// Обработать инициализацию:
static void _handle_init_(void) {
    if (_engine_init_) return;

    // Инициализируем структуру движка:
    g_Engine.running = true;
    g_Engine.window_pool = Array_create(sizeof(Window*), 256);
    mtx_init(&g_Engine.window_pool_mutex, mtx_plain);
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

    // Освобождаем память:
    Array_destroy(&g_Engine.window_pool);
    mtx_destroy(&g_Engine.window_pool_mutex);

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

    // Запускаем модули:
    Module_start();

    // Главный цикл:
    while (g_Engine.running) {
        // Обрабатываем события:
        _handle_events_();

        // Обрабатываем модули:
        Module_update();

        // Задержка цикла:
        Time_delay(1.0 / 10.0);
    }

    // Уничтожаем модули:
    Module_destroy();
}


// Запустить движок:
void Engine_run(void) {
    _handle_init_();  // Инициализируем движок.
    _mainloop_();     // Запускаем главный цикл.
    _handle_exit_();  // Освобождаем ресурсы движка.
}


// Закрыть движок:
void Engine_exit(void) {
    if (!_engine_init_) return;
    g_Engine.running = false;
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


// Получить окно по индексу в пулле:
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
