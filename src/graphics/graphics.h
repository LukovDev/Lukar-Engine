//
// graphics.h - Модуль графики.
//
// Монолитный модуль, построенный на SDL3 и SDL_GPU обертке.
// Является способом взаимодействия с окнами. Не содержит главный цикл.
//

#pragma once

#ifdef __cplusplus
extern "C" {
#endif


// Подключаем:
#include "input.h"
#include "window.h"


// Инициализация модуля графики:
bool graphics_init(void);

// Уничтожение модуля графики:
bool graphics_destroy(void);


#ifdef __cplusplus
}
#endif
