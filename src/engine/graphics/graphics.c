//
// graphics.h - Модуль графики.
//
// Монолитный модуль, построенный на SDL3 и SDL_GPU обертке.
// Является способом взаимодействия с окнами. Не содержит главный цикл.
//

// Подключаем:
#include <core/core.h>
#include <SDL3/SDL.h>
#include "graphics.h"


// Локальные переменные:
static bool _init_ = false;


// Замена логгера SDL на собственный:
static void SDLCALL _replace_sdl_logger_(
    [[maybe_unused]] void *userdata,
    [[maybe_unused]] int category,
    [[maybe_unused]] SDL_LogPriority priority,
    [[maybe_unused]] const char *message
) {
    const char *lvl = "I";
    switch (priority) {
        case SDL_LOG_PRIORITY_VERBOSE:
        case SDL_LOG_PRIORITY_DEBUG:    lvl = "D"; break;
        case SDL_LOG_PRIORITY_INFO:     lvl = "I";  break;
        case SDL_LOG_PRIORITY_WARN:     lvl = "W";  break;
        case SDL_LOG_PRIORITY_ERROR:    lvl = "E"; break;
        case SDL_LOG_PRIORITY_CRITICAL: lvl = "F"; break;
        default: break;
    }
    log_msg("[%s]: %s\n", lvl, message);
}


// Инициализация модуля графики:
bool graphics_init(void) {
    if (_init_) return false;

    // Устанавливаем логгер SDL_Log на собственный (до SDL_Init):
    SDL_SetLogOutputFunction(_replace_sdl_logger_, NULL);

    // Инициализация SDL:
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        log_msg("[E] SDL_Init: %s\n", SDL_GetError());
        return false;
    }

    // Включить нативный Wayland на Linux вместо XWayland:
    if (PLATFORM_LINUX) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "wayland,x11");
    }

    _init_ = true;
    return true;
}


// Уничтожение модуля графики:
bool graphics_destroy(void) {
    if (!_init_) return false;
    SDL_Quit();
    _init_ = false;
    return true;
}
