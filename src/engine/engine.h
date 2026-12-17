//
// engine.h - Главный модуль движка. Создаёт основной цикл программы и организует работу систем.
//

#pragma once


// Подключаем:
#include <core/core.h>
#include "graphics/graphics.h"
#include "ecs.h"
#include "module.h"
#include "node.h"


// Объявление структур:
typedef struct Engine Engine;  // Движок.


// Движок:
struct Engine {
    bool running;             // Флаг работы главного цикла.
    uint64_t start_ticks;     // Время с момента старта движка (в тиках).
    uint32_t target_fps;      // Установленный целевой фпс.
    double dtime;             // Дельта времени главного цикла.
    Array *window_pool;       // Пул окон.
    mtx_t window_pool_mutex;  // Мьютекс для работы с пулом окон.
    ECS *ecs;                 // Главная структура мира.
};


// Глобальные переменные:
extern Engine g_Engine;


// Точка входа в движок:
void Engine_entry(void);

// Закрыть движок:
void Engine_exit(void);

// Получить время со старта движка в секундах:
double Engine_get_time(void);

// Получить время со старта движка в миллисекундах:
double Engine_get_time_ms(void);

// Получить время со старта движка в наносекундах:
double Engine_get_time_ns(void);

// Создать окно (после создание необходимо его открыть через Window_open):
Window* Engine_create_window(void);

// Уничтожить окно:
void Engine_destroy_window(uint32_t id);

// Получить окно по индексу в пуле:
Window* Engine_get_window(size_t index);

// Получить окно по его айди:
Window* Engine_get_window_by_id(uint32_t id);
