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


// Константы:
static const double ENGINE_DEFAULT_TARGET_FPS = 60.0;


// Объявление структур:
typedef struct Engine Engine;  // Движок.


// Движок:
struct Engine {
    bool running;       // Флаг работы главного цикла.
    uint64_t uptime;    // Время с момента старта движка (в нс).
    ECS *ecs;           // Главная структура мира.
    double dtime;       // Дельта времени главного цикла (в секундах).
    double target_fps;  // Целевой фпс главного цикла.
};


// Точка входа в движок:
void Engine_entry(void);

// Закрыть движок:
void Engine_exit(void);

// Получить состояние работы главного цикла:
bool Engine_get_running(void);

// Получить время с момента старта движка (в нс):
uint64_t Engine_get_uptime(void);

// Получить ECS движка:
ECS* Engine_get_ecs(void);

// Получить дельту времени главного цикла (в секундах):
double Engine_get_dtime(void);

// Получить установленный целевой фпс:
double Engine_get_target_fps(void);

// Установить целевой фпс:
void Engine_set_target_fps(double target_fps);

// Получить экземпляр структуры движка:
Engine* Engine_get_engine(void);

// Создать окно (после создание необходимо его открыть через Window_open):
Window* Engine_create_window(void);

// Уничтожить окно:
void Engine_destroy_window(uint32_t id);

// Получить окно по индексу в пуле:
Window* Engine_get_window(size_t index);

// Получить окно по его айди:
Window* Engine_get_window_by_id(uint32_t id);

// Получить время со старта движка в секундах:
double Engine_get_time(void);

// Получить время со старта движка в миллисекундах:
double Engine_get_time_ms(void);

// Получить время со старта движка в наносекундах:
double Engine_get_time_ns(void);

// Получить текущий фпс главного цикла:
double Engine_get_fps(void);
