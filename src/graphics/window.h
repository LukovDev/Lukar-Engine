//
// window.h - Модуль окна программы.
//
// Монолитный модуль, построенный на SDL3 и SDL_GPU обертке.
// Является способом взаимодействия с окнами. Не содержит главный цикл.
//

#pragma once


// Подключаем:
#include <core/core.h>
#include <SDL3/SDL.h>


// Объявление структур:
typedef struct Input Input;    // Псевдообъявление чтобы избежать циклического включения файлов.
typedef struct Window Window;  // Структура окна.


// Структура окна:
struct Window {
    // Внутренние параметры (для работы окна):
    struct {
        SDL_Window *app;  // Внутренний объект окна SDL3.
        SDL_WindowID id;  // ID окна (нужен для фильтрации событий).
        uint64_t freq;    // Частота таймера.
        uint64_t uptime;  // Время в секундах от начала создания окна.
        Input *input;     // Система ввода.
        bool opened;      // Окно открыто (после Window_open).
        bool closing;     // Запрос на закрытие окна. Обрабатывается в разрешенном месте.
    } vars;

    // Конфигурация окна (настройки):
    struct {
        char title[256];  // 255 символа для заголовка окна + 1 для '\0'.
        Pixmap *icon;     // Иконка окна.
        bool visible;     // Видимость окна (скрыт/виден).
        bool titlebar;    // Видимость заголовка окна (скрыт/виден).
        bool resizable;   // Масштабируемость окна.
        bool fullscreen;  // Полноэкранный режим.
        bool always_top;  // Всегда на переднем плане.

        union {
            int size[2];  // Размер окна.
            struct {
                int width;   // Ширина окна.
                int height;  // Высота окна.
            };
        };

        union {
            int position[2];  // Позиция окна.
            struct {
                int x;  // Позиция окна по ширине.
                int y;  // Позиция окна по высоте.
            };
        };

        union {
            int min_size[2];  // Минимальный размер окна.
            struct {
                int min_width;   // Минимальный размер окна по ширине.
                int min_height;  // Минимальный размер окна по высоте.
            };
        };

        union {
            int max_size[2];  // Максимальный размер окна.
            struct {
                int max_width;   // Максимальный размер окна по ширине.
                int max_height;  // Максимальный размер окна по высоте.
            };
        };
    } config;

    // Функции сцены:
    struct {
        void (*start)   (Window *self);  // Вызывается после создания окна.
        void (*destroy) (Window *self);  // Вызывается при закрытии окна.
        void (*resize)  (Window *self, int width, int height);  // Вызывается при изменении размера окна.
        void (*show)    (Window *self);  // Вызывается при разворачивании окна.
        void (*hide)    (Window *self);  // Вызывается при сворачивании окна.
    } scene;
};


// Создать окно:
[[nodiscard]] Window* Window_create(void);

// Уничтожить окно:
void Window_destroy(Window **window);

// Открыть окно:
bool Window_open(Window *self);

// Закрыть окно:
bool Window_close(Window *self);

// Обработать событие:
void Window_handle_event(Window *self, const SDL_Event *event);

// Установить заголовок окна:
PRINTF_FORMAT(2, 3) void Window_set_title(Window *self, const char *title, ...);

// Получить заголовок окна:
const char* Window_get_title(Window *self);

// Установить иконку окна:
void Window_set_icon(Window *self, Pixmap *icon);

// Получить иконку окна:
Pixmap* Window_get_icon(Window *self);

// Установить видимость окна:
void Window_set_visible(Window *self, bool visible);

// Получить видимость окна:
bool Window_get_visible(Window *self);

// Установить видимость заголовка окна:
void Window_set_titlebar(Window *self, bool titlebar);

// Получить видимость заголовка окна:
bool Window_get_titlebar(Window *self);

// Установить масштабируемость окна:
void Window_set_resizable(Window *self, bool resizable);

// Получить масштабируемость окна:
bool Window_get_resizable(Window *self);

// Установить полноэкранный режим:
void Window_set_fullscreen(Window *self, bool fullscreen);

// Получить полноэкранный режим:
bool Window_get_fullscreen(Window *self);

// Установить всегда на переднем плане или нет:
void Window_set_always_top(Window *self, bool on_top);

// Получить всегда на переднем плане или нет:
bool Window_get_always_top(Window *self);

// Установить размер окна:
void Window_set_size(Window *self, int width, int height);

// Получить размер окна:
void Window_get_size(Window *self, int *width, int *height);

// Установить ширину окна:
void Window_set_width(Window *self, int width);

// Получить ширину окна:
int Window_get_width(Window *self);

// Установить высоту окна:
void Window_set_height(Window *self, int height);

// Получить высоту окна:
int Window_get_height(Window *self);

// Установить позицию окна:
void Window_set_position(Window *self, int x, int y);

// Получить позицию окна:
void Window_get_position(Window *self, int *x, int *y);

// Установить минимальный размер окна:
void Window_set_min_size(Window *self, int width, int height);

// Получить минимальный размер окна:
void Window_get_min_size(Window *self, int *width, int *height);

// Установить максимальный размер окна:
void Window_set_max_size(Window *self, int width, int height);

// Получить максимальный размер окна:
void Window_get_max_size(Window *self, int *width, int *height);

// Получить центр окна:
void Window_get_center(Window *self, int *x, int *y);

// В фокусе ли окно:
bool Window_is_focused(Window *self);

// Свёрнуто ли окно:
bool Window_is_hide(Window *self);

// Развернуть окно на весь экран:
void Window_maximize(Window *self);

// Свернуть окно в панель задач:
void Window_minimize(Window *self);

// Восстановить обычное состояние окна:
void Window_restore(Window *self);

// Перенести окно на передний план:
void Window_raise(Window *self);

// Получить тики таймера:
uint64_t Window_get_ticks(Window *self);

// Получить время со старта окна:
double Window_get_time(Window *self);

// Получить айди этого окна:
uint32_t Window_get_id(Window *self);

// Получить айди окна у события:
uint32_t Window_get_event_id(const SDL_Event *event);

// Получить айди дисплея на котором расположено это окно:
uint32_t Window_get_display_id(Window *self);

// Получить размер дисплея:
bool Window_get_display_size(Window *self, uint32_t id, int *width, int *height);

// Получить размер окна в реальных пикселях:
void Window_get_pixel_size(Window *self, int *width, int *height);

// Получить ширину окна в реальных пикселях:
int Window_get_pixel_width(Window *self);

// Получить высоту окна в реальных пикселях:
int Window_get_pixel_height(Window *self);

// Получить коэффициент масштабирования дисплея для окна:
float Window_get_display_scale(Window *self);

// Получить плотность пикселей окна:
float Window_get_pixel_density(Window *self);
