//
// graphics.h - Модуль графики.
//
// Монолитный модуль, построенный на SDL3 и SDL_GPU обертке.
// Является способом взаимодействия с окнами. Не содержит главный цикл.
//

#pragma once


// Подключаем:
#include "input.h"
#include "renderer.h"
#include "window.h"


// Инициализация модуля графики:
bool graphics_init(void);

// Уничтожение модуля графики:
bool graphics_destroy(void);
