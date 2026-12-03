//
// engine.h - Главный модуль движка. Создаёт основной цикл программы и организует работу систем.
//

#pragma once


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>
#include "ecs.h"
#include "module.h"
#include "node.h"


// Объявление структур:
typedef struct Engine Engine;  // Движок.


// Движок:
struct Engine {
    bool running;             // Флаг работы главного цикла.
    uint64_t timer_freq;      // Частота таймера.
    uint64_t start_time;      // Время с момента старта движка.
    uint32_t target_fps;      // Установленный целевой фпс.
    Array *window_pool;       // Пул окон.
    mtx_t window_pool_mutex;  // Мьютекс для работы с пулом окон.
    ECS *ecs;                 // Главная структура мира.
};


// Глобальные переменные:
extern Engine g_Engine;


// Запустить движок:
void Engine_run(void);

// Закрыть движок:
void Engine_exit(void);

// Создать окно (после создание необходимо его открыть через Window_open):
Window* Engine_create_window(void);

// Уничтожить окно:
void Engine_destroy_window(uint32_t id);

// Получить окно по индексу в массиве:
Window* Engine_get_window(size_t index);

// Получить окно по его айди:
Window* Engine_get_window_by_id(uint32_t id);

// Получить время со старта движка в секундах:
double Engine_get_time(void);
