//
// engine.c - Главный модуль движка. Создаёт основной цикл программы и организует работу систем.
//


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>
#include "engine.h"


// Глобальные переменные:
Engine g_engine = {};


// Обработать инициализацию:
static void _handle_init_(void) {
    if (g_engine.init) return;
    g_engine.window_pool = Array_create(sizeof(Window*), 256);
    g_engine.running = true;
    g_engine.init = true;
}


// Обработать удаление:
static void _handle_destroy_(void) {
    if (!g_engine.init) return;

    // Уничтожаем все окна:
    for (size_t i=0; i < Array_len(g_engine.window_pool); i++) {
        Window *window = (Window*)Array_get_ptr(g_engine.window_pool, i);
        Window_destroy(&window);
    }

    // Освобождаем память:
    Array_destroy(&g_engine.window_pool);

    // Обнуляем структуру:
    g_engine = (Engine){};
}


// Главная функция движка (главный цикл):
void engine(void) {
    // Инициализируем движок:
    _handle_init_();

    Window *wind = engine_create_window();
    Window_open(wind);

    // Главный цикл программы:
    while (g_engine.running) {
        // Обрабатываем события:
        engine_handle_events();

        // Если окон нет:
        if (Array_len(g_engine.window_pool) == 0) {
            g_engine.running = false;
            break;
        }

        if (Array_len(g_engine.window_pool)) {
            // Обрабатываем нажатие клавиш в первом окне:
            if (wind->vars.opened && Input_get_key_down(wind)[K_1]) {
                log_msg("pressed 1\n");
                Window *w = engine_create_window();
                Window_open(w);
                Window_set_title(w, "My window is %d", w->vars.id);
            }
        }

        Time_delay(1.0 / 60.0);
    }

    // Освобождаем ресурсы движка:
    _handle_destroy_();
}


// Обработать события:
void engine_handle_events(void) {
    if (!g_engine.init || !g_engine.window_pool) return;

    // Очищаем системы ввода окон перед обработкой событий:
    for (size_t i=0; i < Array_len(g_engine.window_pool); i++) {
        Input_clear(engine_get_window(i));
    }

    // Обрабатываем события SDL:
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // Событие закрытия программы:
        if (event.type == SDL_EVENT_QUIT) {
            g_engine.running = false;
        }

        // Обрабатываем события для каждого из окон:
        for (size_t i=0; i < Array_len(g_engine.window_pool); i++) {
            Window_handle_event(engine_get_window(i), &event);
        }
    }

    // Обрабатываем закрытие окон (важно обработать closing флаг у окон!):
    for (size_t i = Array_len(g_engine.window_pool); i > 0; i--) {
        size_t idx = i - 1;
        Window *window = engine_get_window(idx);
        if (window && window->vars.closing) {
            Window_destroy(&window);
            Array_remove(g_engine.window_pool, idx, nullptr);
        }
    }
}


// Создать окно (после создание необходимо его открыть через Window_open):
Window* engine_create_window(void) {
    if (!g_engine.init || !g_engine.window_pool) return nullptr;
    Window *window = Window_create();
    Array_push(g_engine.window_pool, &window);
    return window;
}


// Уничтожить окно:
void engine_destroy_window(uint32_t id) {
    if (!g_engine.init || !g_engine.window_pool) return;

    // Линейный поиск. Окон все равно будет не так много, так что не страшно:
    for (size_t i = 0; i < Array_len(g_engine.window_pool); i++) {
        Window *window = (Window*)Array_get_ptr(g_engine.window_pool, i);
        if (!window) continue;
        if (window->vars.id == id) {
            Window_destroy(&window);
            Array_remove(g_engine.window_pool, i, nullptr);
        }
    }
}


// Получить окно по индексу в пулле:
Window* engine_get_window(size_t index) {
    if (!g_engine.init || !g_engine.window_pool) return nullptr;
    return (Window*)Array_get_ptr(g_engine.window_pool, index);
}
