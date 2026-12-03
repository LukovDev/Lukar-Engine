//
// timer.c - Модуль таймера, основанный на SDL3.
//


// Подключаем:
#include <core/core.h>
#include <SDL3/SDL.h>
#include "graphics.h"
#include "timer.h"


// Локальные переменные:
static bool _init_ = false;


// Инициализировать модуль таймера:
void Timer_init(void) {
    if (_init_) return;
    // Необходимо чтобы знать когда SDL инициализирован.
    _init_ = true;
}


// Уничтожить модуль таймера:
void Timer_destroy(void) {
    if (!_init_) return;
    _init_ = false;
}


// Получить частоту таймера:
uint64_t Timer_get_freq(void) {
    if (!_init_) return 0;
    return SDL_GetPerformanceFrequency();
}


// Получить тики:
uint64_t Timer_get_ticks(void) {
    if (!_init_) return 0;
    return SDL_GetPerformanceCounter();
}


// Получить время:
double Timer_time(uint64_t ticks, uint64_t freq) {
    if (!_init_) return 0.0;
    return (double)(SDL_GetPerformanceCounter() - ticks) / (double)freq;
}


// Получить время в мс:
double Timer_time_ms(uint64_t ticks, uint64_t freq) {
    if (!_init_) return 0.0;
    return ((double)(SDL_GetPerformanceCounter() - ticks) * 1000.0) / (double)freq;
}


// Получить время в нс:
double Timer_time_ns(uint64_t ticks, uint64_t freq) {
    if (!_init_) return 0.0;
    return ((double)(SDL_GetPerformanceCounter() - ticks) * 1000000000.0) / (double)freq;
}


// Сделать задержку в секундах:
void Timer_delay(double delay) {
    if (!_init_) return;
    SDL_Delay((uint32_t)(delay * 1000.0));
}


// Сделать задержку в мс:
void Timer_delay_ms(uint32_t delay) {
    if (!_init_) return;
    SDL_Delay(delay);
}


// Сделать задержку в нс:
void Timer_delay_ns(uint64_t delay) {
    if (!_init_) return;
    SDL_DelayNS(delay);
}
