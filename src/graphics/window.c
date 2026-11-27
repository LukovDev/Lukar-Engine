//
// window.h - Модуль окна программы.
//
// Монолитный модуль, построенный на SDL3 и SDL_GPU обертке.
// Является способом взаимодействия с окнами. Не содержит главный цикл.
//


// Подключаем:
#include <core/core.h>
#include "input.h"
#include "window.h"


// Реализация установки позиции курсора мыши для системы ввода:
static void Impl_set_mouse_pos(Window *self, int x, int y) {
    if (!self || !self->vars.app || !self->vars.input || !self->vars.input->keyboard) return;
    SDL_WarpMouseInWindow(self->vars.app, x, y);
}


// Реализация установки видимости курсора мыши для системы ввода:
static void Impl_set_mouse_visible(Window *self, bool visible) {
    if (!self || !self->vars.app || !self->vars.input || !self->vars.input->keyboard) return;
    visible ? SDL_ShowCursor() : SDL_HideCursor();
    self->vars.input->mouse->visible = visible;
}


// Создать окно:
[[nodiscard]] Window* Window_create(void) {
    Window *window = (Window*)mm_alloc(sizeof(Window));

    // Внутренние параметры:
    window->vars.app = nullptr;
    window->vars.id = 0;
    window->vars.freq = 0;
    window->vars.uptime = 0;  // Устанавливается после открытия окна.
    window->vars.input = Input_create(Impl_set_mouse_pos, Impl_set_mouse_visible);
    window->vars.opened = false;
    window->vars.closing = false;

    // Конфигурация окна:
    memset(window->config.title, 0, 256 * sizeof(char));
    window->config.icon = nullptr;
    window->config.visible = true;
    window->config.titlebar = true;
    window->config.resizable = true;
    window->config.fullscreen = false;
    window->config.always_top = false;
    window->config.width = 960;
    window->config.height = 540;
    window->config.x = -1;  // Выравнивание по центру экрана.
    window->config.y = -1;  // Выравнивание по центру экрана.
    window->config.min_width = 0;
    window->config.min_height = 0;
    window->config.max_width = 0;
    window->config.max_height = 0;

    // Функции сцены:
    window->scene.start = nullptr;
    window->scene.destroy = nullptr;
    window->scene.resize = nullptr;
    window->scene.show = nullptr;
    window->scene.hide = nullptr;
    return window;
}


// Уничтожить окно:
void Window_destroy(Window **window) {
    if (!window || !*window) return;

    // Если окно создано, закрываем его:
    if ((*window)->vars.app) {
        SDL_DestroyWindow((*window)->vars.app);
    }

    // Уничтожаем иконку:
    if ((*window)->config.icon != nullptr) {
        Pixmap_destroy(&(*window)->config.icon);
    }

    // Освобождаем память системы ввода:
    if ((*window)->vars.input) Input_destroy(&(*window)->vars.input);

    // Освобождаем память окна:
    mm_free(*window);
    *window = nullptr;
}


// Открыть окно (true = успех):
bool Window_open(Window *self) {
    if (!self) {
        log_msg("[E] Window_open: \"self\" is invalid.\n");
        return false;
    }
    if (self->vars.opened || self->vars.app) {
        log_msg("[E] Window_open: Already open.\n");
        return false;
    }

    // Создаём окно:
    SDL_WindowFlags flags = SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (self->config.resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (!self->config.titlebar) flags |= SDL_WINDOW_BORDERLESS;
    SDL_Window *window = SDL_CreateWindow(self->config.title, self->config.width, self->config.height, flags);
    if (!window) {
        log_msg("[E] SDL_CreateWindow: %s\n", SDL_GetError());
        return false;
    }

    // Заполняем внутренние параметры:
    self->vars.app = window;
    self->vars.id = SDL_GetWindowID(window);
    self->vars.freq = SDL_GetPerformanceFrequency();
    self->vars.uptime = Window_get_ticks(self);
    self->vars.opened = true;
    self->vars.closing = false;

    // Настраиваем окно:
    Window_set_title(self, "%s", self->config.title);
    Window_set_icon(self, self->config.icon);
    // Window_set_titlebar(self, self->config.titlebar);
    // Window_set_resizable(self, self->config.resizable);
    Window_set_fullscreen(self, self->config.fullscreen);
    Window_set_always_top(self, self->config.always_top);
    Window_set_position(self, self->config.x, self->config.y);
    Window_set_min_size(self, self->config.min_width, self->config.min_height);
    Window_set_max_size(self, self->config.max_width, self->config.max_height);
    Window_set_visible(self, self->config.visible);  // Устанавливаем последнее явное состояние.

    if (self->scene.start) {
        self->scene.start(self);
    }

    return true;
}


// Закрыть окно:
bool Window_close(Window *self) {
    if (!self || !self->vars.opened) return false;

    if (self->scene.destroy) {
        self->scene.destroy(self);
    }

    if (self->vars.app) {
        SDL_DestroyWindow(self->vars.app);
        self->vars.app = nullptr;
    }

    self->vars.id = 0;
    self->vars.opened = false;
    self->vars.closing = false;
    return true;
}


// Обработать событие:
void Window_handle_event(Window *self, const SDL_Event *event) {
    if (!self || !self->vars.app || !self->vars.opened || !event) return;
    if (Window_get_event_id(event) != self->vars.id) return;

    // Обрабатываем события окна:
    switch (event->type) {
        // Если окно хотят закрыть:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
            self->vars.closing = true;  // Важно! Необходимо обработать этот флаг и самому закрыть окно!
        } break;

        // Если размер окна изменился:
        case SDL_EVENT_WINDOW_RESIZED: {
            if (event->window.data1 > 0 && event->window.data2 > 0) {
                if (self->scene.resize) self->scene.resize(self, event->window.data1, event->window.data2);
            }
        } break;

        // Окно развернули:
        case SDL_EVENT_WINDOW_RESTORED: {
            if (self->scene.show) self->scene.show(self);
        } break;

        // Окно свернули:
        case SDL_EVENT_WINDOW_MINIMIZED: {
            if (self->scene.hide) self->scene.hide(self);
        } break;
    }

    // Обрабатываем систему ввода:
    Input_handler(self, event);
}


// Установить заголовок окна:
void Window_set_title(Window *self, const char *title, ...) {
    if (!self) return;
    va_list args;
    va_start(args, title);
    vsnprintf(self->config.title, sizeof(self->config.title), title, args);
    va_end(args);
    if (self->vars.app) SDL_SetWindowTitle(self->vars.app, self->config.title);
}


// Получить заголовок окна:
const char* Window_get_title(Window *self) {
    if (!self || !self->vars.app) return nullptr;
    return SDL_GetWindowTitle(self->vars.app);
}


// Установить иконку окна:
void Window_set_icon(Window *self, Pixmap *icon) {
    if (!self) return;

    // Проверяем валидность иконки:
    if (icon && (icon->channels < 3 || icon->channels > 4 || icon->is_hdr)) {
        if (icon->channels < 3) log_msg("[W] Window_set_icon: Icon must have at least 3 channels.\n");
        if (icon->channels > 4) log_msg("[W] Window_set_icon: Icon should have no more than 4 channels.\n");
        if (icon->is_hdr) log_msg("[W] Window_set_icon: Icon should not be HDR.\n");
        return;
    }

    // Если какая-то иконка уже установлена, уничтожаем ее и делаем копию устанавливаемой:
    if (self->config.icon) Pixmap_destroy(&self->config.icon);
    self->config.icon = Pixmap_copy(icon);

    if (!icon) {
        if (self->vars.app) SDL_SetWindowIcon(self->vars.app, nullptr);
    } else {
        SDL_Surface *sdl_icon = SDL_CreateSurfaceFrom(
            icon->width, icon->height, icon->channels == 4 ? SDL_PIXELFORMAT_RGBA32 : SDL_PIXELFORMAT_RGB24,
            icon->data, icon->width * icon->channels);
        if (sdl_icon && self->vars.app) {
            SDL_SetWindowIcon(self->vars.app, sdl_icon);
            SDL_DestroySurface(sdl_icon);
        }
    }
}


// Получить иконку окна:
Pixmap* Window_get_icon(Window *self) {
    if (!self) return nullptr;
    return self->config.icon;
}


// Установить видимость окна:
void Window_set_visible(Window *self, bool visible) {
    if (!self) return;
    self->config.visible = visible;
    if (self->vars.app) {
        if (visible) SDL_ShowWindow(self->vars.app);
        else SDL_HideWindow(self->vars.app);
    }
}


// Получить видимость окна:
bool Window_get_visible(Window *self) {
    if (!self) return false;
    return self->config.visible;
}


// Установить видимость заголовка окна:
void Window_set_titlebar(Window *self, bool titlebar) {
    if (!self) return;
    self->config.titlebar = titlebar;
    if (self->vars.app) SDL_SetWindowBordered(self->vars.app, titlebar);
}


// Получить видимость заголовка окна:
bool Window_get_titlebar(Window *self) {
    if (!self) return false;
    return self->config.titlebar;
}


// Установить масштабируемость окна:
void Window_set_resizable(Window *self, bool resizable) {
    if (!self) return;
    self->config.resizable = resizable;
    if (self->vars.app) SDL_SetWindowResizable(self->vars.app, resizable);
}


// Получить масштабируемость окна:
bool Window_get_resizable(Window *self) {
    if (!self) return false;
    return self->config.resizable;
}


// Установить полноэкранный режим:
void Window_set_fullscreen(Window *self, bool fullscreen) {
    if (!self) return;
    self->config.fullscreen = fullscreen;
    if (self->vars.app) SDL_SetWindowFullscreen(self->vars.app, fullscreen ? SDL_WINDOW_FULLSCREEN : 0);
}


// Получить полноэкранный режим:
bool Window_get_fullscreen(Window *self) {
    if (!self) return false;
    return self->config.fullscreen;
}


// Установить всегда на переднем плане или нет:
void Window_set_always_top(Window *self, bool on_top) {
    if (!self) return;
    self->config.always_top = on_top;
    if (self->vars.app) SDL_SetWindowAlwaysOnTop(self->vars.app, on_top);
}


// Получить всегда на переднем плане или нет:
bool Window_get_always_top(Window *self) {
    if (!self) return false;
    return self->config.always_top;
}


// Установить размер окна:
void Window_set_size(Window *self, int width, int height) {
    if (!self) return;
    self->config.width = width;
    self->config.height = height;
    if (self->vars.app) SDL_SetWindowSize(self->vars.app, width, height);
}


// Получить размер окна:
void Window_get_size(Window *self, int *width, int *height) {
    if (!self || !self->vars.app) return;
    SDL_GetWindowSize(self->vars.app, width, height);
}


// Установить ширину окна:
void Window_set_width(Window *self, int width) {
    if (!self) return;
    self->config.width = width;
    if (self->vars.app) SDL_SetWindowSize(self->vars.app, width, self->config.height);
}


// Получить ширину окна:
int Window_get_width(Window *self) {
    if (!self || !self->vars.app) return 0;
    int width;
    SDL_GetWindowSize(self->vars.app, &width, nullptr);
    return width;
}


// Установить высоту окна:
void Window_set_height(Window *self, int height) {
    if (!self) return;
    self->config.height = height;
    if (self->vars.app) SDL_SetWindowSize(self->vars.app, self->config.width, height);
}


// Получить высоту окна:
int Window_get_height(Window *self) {
    if (!self || !self->vars.app) return 0;
    int height;
    SDL_GetWindowSize(self->vars.app, nullptr, &height);
    return height;
}


// Установить позицию окна:
void Window_set_position(Window *self, int x, int y) {
    if (!self || !self->vars.app) return;

    // Обрабатываем позицию окна (координаты -1 означают выравнивание по центру экрана):
    int pos_x = (x == -1) ? (int)SDL_WINDOWPOS_CENTERED : x;
    int pos_y = (y == -1) ? (int)SDL_WINDOWPOS_CENTERED : y;
    SDL_SetWindowPosition(self->vars.app, pos_x, pos_y);
}


// Получить позицию окна:
void Window_get_position(Window *self, int *x, int *y) {
    if (!self || !self->vars.app) return;
    SDL_GetWindowPosition(self->vars.app, x, y);
}


// Установить минимальный размер окна:
void Window_set_min_size(Window *self, int width, int height) {
    if (!self) return;
    self->config.min_width = width;
    self->config.min_height = height;
    if (self->vars.app) SDL_SetWindowMinimumSize(self->vars.app, width, height);
}


// Получить минимальный размер окна:
void Window_get_min_size(Window *self, int *width, int *height) {
    if (!self || !self->vars.app) return;
    SDL_GetWindowMinimumSize(self->vars.app, width, height);
}


// Установить максимальный размер окна:
void Window_set_max_size(Window *self, int width, int height) {
    if (!self) return;
    self->config.max_width = width;
    self->config.max_height = height;
    if (self->vars.app) SDL_SetWindowMaximumSize(self->vars.app, width, height);
}


// Получить максимальный размер окна:
void Window_get_max_size(Window *self, int *width, int *height) {
    if (!self || !self->vars.app) return;
    SDL_GetWindowMaximumSize(self->vars.app, width, height);
}


// Получить центр окна:
void Window_get_center(Window *self, int *x, int *y) {
    if (!self || !self->vars.app) return;
    int w, h;
    SDL_GetWindowSize(self->vars.app, &w, &h);
    if (x) *x = w / 2;
    if (y) *y = h / 2;
}


// В фокусе ли окно:
bool Window_is_focused(Window *self) {
    if (!self || !self->vars.app) return false;
    return (SDL_GetWindowFlags(self->vars.app) & SDL_WINDOW_INPUT_FOCUS) != 0;
}


// Свёрнуто ли окно:
bool Window_is_hide(Window *self) {
    if (!self || !self->vars.app) return false;
    return (SDL_GetWindowFlags(self->vars.app) & SDL_WINDOW_MINIMIZED) != 0;
}


// Развернуть окно на весь экран:
void Window_maximize(Window *self) {
    if (!self || !self->vars.app) return;
    SDL_MaximizeWindow(self->vars.app);
}


// Свернуть окно в панель задач:
void Window_minimize(Window *self) {
    if (!self || !self->vars.app) return;
    SDL_MinimizeWindow(self->vars.app);
}


// Восстановить обычное состояние окна:
void Window_restore(Window *self) {
    if (!self || !self->vars.app) return;
    SDL_RestoreWindow(self->vars.app);
}


// Перенести окно на передний план:
void Window_raise(Window *self) {
    if (!self || !self->vars.app) return;
    SDL_RaiseWindow(self->vars.app);
}


// Получить тики таймера:
uint64_t Window_get_ticks(Window *self) {
    if (!self || !self->vars.app) return 0;
    return SDL_GetPerformanceCounter();
}


// Получить время со старта окна:
double Window_get_time(Window *self) {
    if (!self || !self->vars.app) return 0.0;
    return (double)(SDL_GetPerformanceCounter() - self->vars.uptime) / (double)self->vars.freq;
}


// Получить айди этого окна:
uint32_t Window_get_id(Window *self) {
    if (!self || !self->vars.app) return 0;
    return (uint32_t)self->vars.id;
}


// Получить айди окна у события:
uint32_t Window_get_event_id(const SDL_Event *event) {
    SDL_Window *window = SDL_GetWindowFromEvent(event);
    return window ? SDL_GetWindowID(window) : 0;
}


// Получить айди дисплея на котором расположено это окно:
uint32_t Window_get_display_id(Window *self) {
    if (!self || !self->vars.app) return 0;
    return (uint32_t)SDL_GetDisplayForWindow(self->vars.app);
}


// Получить размер дисплея:
bool Window_get_display_size(Window *self, uint32_t id, int *width, int *height) {
    if (!self || !self->vars.app) return false;
    SDL_Rect rect = {};
    if (!SDL_GetDisplayUsableBounds((SDL_DisplayID)id, &rect)) return false;
    *width = rect.w;
    *height = rect.h;
    return true;
}


// Получить размер окна в реальных пикселях:
void Window_get_pixel_size(Window *self, int *width, int *height) {
    if (!self || !self->vars.app) return;
    SDL_GetWindowSizeInPixels(self->vars.app, width, height);
}


// Получить ширину окна в реальных пикселях:
int Window_get_pixel_width(Window *self) {
    if (!self || !self->vars.app) return 0;
    int width = 0;
    SDL_GetWindowSizeInPixels(self->vars.app, &width, nullptr);
    return width;
}


// Получить высоту окна в реальных пикселях:
int Window_get_pixel_height(Window *self) {
    if (!self || !self->vars.app) return 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(self->vars.app, nullptr, &height);
    return height;
}


// Получить коэффициент масштабирования дисплея для окна:
float Window_get_display_scale(Window *self) {
    if (!self || !self->vars.app) return 1.0f;
    return SDL_GetWindowDisplayScale(self->vars.app);
}


// Получить плотность пикселей окна:
float Window_get_pixel_density(Window *self) {
    if (!self || !self->vars.app) return 1.0f;
    return SDL_GetWindowPixelDensity(self->vars.app);
}
