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


// Локальные переменные:
static Engine _engine_ = {};        // Структура движка.
static bool _engine_init_ = false;  // Флаг состояния инициализации движка.
static Array *_window_pool_;        // Пул окон.
static mtx_t _window_pool_mutex_;   // Мьютекс для работы с пулом окон.


// Обработать инициализацию:
static void _handle_init_(void) {
    if (_engine_init_) return;
    Module_sort();   // Сортируем модули по приоритету.

    // Инициализируем структуру движка:
    _engine_ = (Engine){};  // Сбрасываем на непредвиденный случай.
    _engine_.running = true;
    _engine_.uptime = 0;
    _engine_.ecs = ECS_create();
    _engine_.dtime = 0.0;
    _engine_.target_fps = ENGINE_DEFAULT_TARGET_FPS;

    // Пул окон:
    _window_pool_ = Array_create(sizeof(Window*), 256);
    mtx_init(&_window_pool_mutex_, mtx_plain);

    _engine_.uptime = Time_ticks();
    _engine_init_ = true;

    // Запускаем модули, до инициализации сабмодулей:
    Module_entry();

    // Инициализируем графику и рендерер:
    graphics_init();  // Подготавливает другие сабмодули графики и инициализирует SDL.
    Renderer_init();  // Подготавливает базовые шейдеры и рендерпайплайны, а также GPUDevice.

    // Запускаем модули, но уже полноценно:
    Module_start();
}


// Обработать закрытие:
static void _handle_exit_(void) {
    if (!_engine_init_) return;

    // Уничтожаем модули:
    Module_destroy();

    // Уничтожаем рендерер:
    Renderer_destroy();  // Отвязывает окна от GPU и удаляет объект GPUDevice.

    // Уничтожаем все окна:
    size_t len = Array_len(_window_pool_);
    for (size_t i = 0; i < len; i++) {
        Window *window = Engine_get_window(i);
        Window_destroy(&window);
    }

    // Освобождаем сабмодули (перед движком, ибо сабмодули могут использовать поля движка):
    graphics_destroy();  // Вызывает выход SDL_Quit().

    // Освобождаем память:
    ECS_destroy(&_engine_.ecs);
    Array_destroy(&_window_pool_);
    mtx_destroy(&_window_pool_mutex_);

    // Обнуляем структуру движка:
    _engine_ = (Engine){};
    _engine_init_ = false;
}


// Обработать события:
static void _handle_events_(void) {
    if (!_engine_init_ || !_window_pool_) return;

    // Очищаем системы ввода окон перед обработкой событий:
    mtx_lock(&_window_pool_mutex_);
    size_t len = Array_len(_window_pool_);
    for (size_t i = 0; i < len; i++) {
        Input_clear(Engine_get_window(i));  // Очищает межкадровые состояния системы ввода у окна.
    }
    mtx_unlock(&_window_pool_mutex_);

    // Обрабатываем события SDL:
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // Событие закрытия программы:
        if (event.type == SDL_EVENT_QUIT) {
            Engine_exit();
        }

        // Обрабатываем события для каждого из окон:
        mtx_lock(&_window_pool_mutex_);
        size_t len = Array_len(_window_pool_);
        for (size_t i = 0; i < len; i++) {
            Window_handle_event(Engine_get_window(i), &event);
        }
        mtx_unlock(&_window_pool_mutex_);
    }

    // Обрабатываем закрытие окон (важно обработать closing флаг!):
    mtx_lock(&_window_pool_mutex_);
    for (size_t i = Array_len(_window_pool_); i > 0; i--) {
        size_t idx = i - 1;
        Window *window = Engine_get_window(idx);
        if (window && window->vars.closing) {
            Window_destroy(&window);
            Array_remove(_window_pool_, idx, nullptr);
        }
    }
    mtx_unlock(&_window_pool_mutex_);
}


// Обработать задержку цикла:
static void _handle_delay_(uint64_t frame_start) {
    if (!_engine_init_) return;

    // Если целевой фпс не равен нулю, задержка есть:
    if (_engine_.target_fps > 0.0) {
        double target = 1.0 / _engine_.target_fps;  // Эталонная задержка.
        double elapsed;  // Сколько прошло времени с начала кадра в секундах.
        do {
            elapsed = Time_time(frame_start);
            if (target - elapsed > 0.002) {  // По 2 мс ожидание:
                Time_sleep_ns(1'000'000);    // Задержка 1 мс + затраты на тайминги ос примерно >1 мс.
            } else {
                Time_cpu_pause();  // Пустое ожидание процессора, без нагрузки на ядро.
            }
        } while (elapsed < target);  // Цикл ожидания тайминга до нужного времени.
    }

    // Получаем дельту времени цикла ТОЛЬКО после задержки выше:
    _engine_.dtime = Time_time(frame_start);
}


// Главный цикл программы:
static void _mainloop_(void) {
    if (!_engine_init_) return;

    // Главный цикл:
    while (_engine_.running) {
        uint64_t frame_start = Time_ticks();

        // Если дельта меньше/равна нулю, присваиваем ей 1/fps либо 1 наносекунда:
        if (_engine_.dtime <= 0.0) _engine_.dtime = (_engine_.target_fps > 0.0) ? (1.0 / _engine_.target_fps) : 1e-9;

        // Обрабатываем события:
        _handle_events_();

        // Обычное обновление подсистем:
        Module_update();
        ECS_update(_engine_.ecs);

        // Задержка главного цикла:
        _handle_delay_(frame_start);
    }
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
    _engine_.running = false;
}


// Получить состояние работы главного цикла:
bool Engine_get_running(void) {
    if (!_engine_init_) return false;
    return _engine_.running;
}


// Получить время с момента старта движка (в нс):
uint64_t Engine_get_uptime(void) {
    if (!_engine_init_) return 0;
    return _engine_.uptime;
}


// Получить ECS движка:
ECS* Engine_get_ecs(void) {
    if (!_engine_init_) return nullptr;
    return _engine_.ecs;
}


// Получить дельту времени главного цикла (в секундах):
double Engine_get_dtime(void) {
    if (!_engine_init_) return 0.0;
    return _engine_.dtime;
}


// Получить установленный целевой фпс:
double Engine_get_target_fps(void) {
    if (!_engine_init_) return 0.0;
    return _engine_.target_fps;
}


// Установить целевой фпс:
void Engine_set_target_fps(double target_fps) {
    if (!_engine_init_) return;
    _engine_.target_fps = target_fps;
}


// Получить экземпляр структуры движка:
Engine* Engine_get_engine(void) {
    if (!_engine_init_) return nullptr;
    return &_engine_;
}


// Создать окно (после создание необходимо его открыть через Window_open):
Window* Engine_create_window(void) {
    if (!_engine_init_ || !_window_pool_) return nullptr;
    mtx_lock(&_window_pool_mutex_);
    Window *window = Window_create();
    Array_push(_window_pool_, &window);
    mtx_unlock(&_window_pool_mutex_);
    return window;
}


// Уничтожить окно:
void Engine_destroy_window(uint32_t id) {
    if (!_engine_init_ || !_window_pool_) return;

    // Линейный поиск. Окон все равно будет не так много, так что не страшно:
    mtx_lock(&_window_pool_mutex_);
    for (size_t i = 0; i < Array_len(_window_pool_); i++) {
        Window *window = Engine_get_window(i);
        if (!window) continue;
        if (window->vars.id == id) {
            Window_destroy(&window);
            Array_remove(_window_pool_, i, nullptr);
            break;
        }
    }
    mtx_unlock(&_window_pool_mutex_);
}


// Получить окно по индексу в пуле:
Window* Engine_get_window(size_t index) {
    if (!_engine_init_ || !_window_pool_) return nullptr;
    return (Window*)Array_get_ptr(_window_pool_, index);
}


// Получить окно по его айди:
Window* Engine_get_window_by_id(uint32_t id) {
    if (!_engine_init_ || !_window_pool_) return nullptr;

    // Линейный поиск. Окон все равно будет не так много, так что не страшно:
    mtx_lock(&_window_pool_mutex_);
    size_t len = Array_len(_window_pool_);
    for (size_t i = 0; i < len; i++) {
        Window *window = Engine_get_window(i);
        if (window->vars.id == id) {
            mtx_unlock(&_window_pool_mutex_);
            return window;
        }
    }
    mtx_unlock(&_window_pool_mutex_);
    return nullptr;
}


// Получить время со старта движка в секундах:
double Engine_get_time(void) {
    if (!_engine_init_) return 0.0;
    return Time_time(_engine_.uptime);
}


// Получить время со старта движка в миллисекундах:
double Engine_get_time_ms(void) {
    if (!_engine_init_) return 0.0;
    return Time_time_ms(_engine_.uptime);
}


// Получить время со старта движка в наносекундах:
double Engine_get_time_ns(void) {
    if (!_engine_init_) return 0.0;
    return Time_time_ns(_engine_.uptime);
}


// Получить текущий фпс главного цикла:
double Engine_get_fps(void) {
    if (!_engine_init_) return 0.0;
    return (_engine_.dtime > 0.0) ? (1.0 / _engine_.dtime) : (0.0);
}
