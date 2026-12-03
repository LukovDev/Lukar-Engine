//
// graphics.h - Модуль графики.
//
// Монолитный модуль, построенный на SDL3 и SDL_GPU обертке.
// Является способом взаимодействия с окнами. Не содержит главный цикл.
//

// Подключаем:
#include <core/core.h>
#include <SDL3/SDL.h>
#include "timer.h"
#include "graphics.h"


// Локальные переменные:
static bool _init_ = false;


// Инициализация модуля графики:
bool graphics_init(void) {
    if (_init_) return false;

    // Инициализация SDL:
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        log_msg("[E] SDL_Init: %s\n", SDL_GetError());
        return false;
    }

    // Включить нативный Wayland на Linux вместо XWayland:
    if (PLATFORM_LINUX) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "wayland,x11");
    }

    // Инициализируем таймер:
    Timer_init();

    _init_ = true;
    return true;
}


// Уничтожение модуля графики:
bool graphics_destroy(void) {
    if (!_init_) return false;
    Timer_destroy();
    SDL_Quit();
    _init_ = false;
    return true;
}
