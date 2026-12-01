//
// engine.h - Главный модуль движка. Создаёт основной цикл программы и организует работу систем.
//

#pragma once


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>


// Объявление структур:
typedef struct Engine Engine;  // Движок.


// Движок:
struct Engine {
    bool init;
    bool running;
    Array *window_pool;
};


// Глобальные переменные:
extern Engine g_engine;


// Главная функция движка (главный цикл):
void engine(void);

// Обработать события:
void engine_handle_events(void);

// Создать окно (после создание необходимо его открыть через Window_open):
Window* engine_create_window(void);

// Уничтожить окно:
void engine_destroy_window(uint32_t id);

// Получить окно по индексу в пулле:
Window* engine_get_window(size_t index);
