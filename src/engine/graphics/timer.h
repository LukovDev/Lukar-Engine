//
// timer.h - Модуль таймера, основанный на SDL3.
//

#pragma once


// Подключаем:
#include <core/core.h>


// Инициализировать модуль таймера:
void Timer_init(void);

// Уничтожить модуль таймера:
void Timer_destroy(void);

// Получить тики:
uint64_t Timer_get_ticks(void);

// Получить время в секундах:
double Timer_time(uint64_t ticks);

// Получить время в миллисекундах:
double Timer_time_ms(uint64_t ticks);

// Получить время в наносекундах:
double Timer_time_ns(uint64_t ticks);

// Сделать задержку в секундах:
void Timer_delay(double delay);

// Сделать задержку в миллисекундах:
void Timer_delay_ms(uint32_t delay);

// Сделать задержку в наносекундах:
void Timer_delay_ns(uint64_t delay);
