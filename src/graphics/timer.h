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

// Получить частоту таймера:
uint64_t Timer_get_freq(void);

// Получить тики:
uint64_t Timer_get_ticks(void);

// Получить время:
double Timer_time(uint64_t ticks, uint64_t freq);

// Получить время в мс:
double Timer_time_ms(uint64_t ticks, uint64_t freq);

// Получить время в нс:
double Timer_time_ns(uint64_t ticks, uint64_t freq);

// Сделать задержку:
void Timer_delay(double delay);

// Сделать задержку в мс:
void Timer_delay_ms(uint32_t delay);

// Сделать задержку в нс:
void Timer_delay_ns(uint64_t delay);
