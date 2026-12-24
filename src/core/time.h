//
// time.h - Модуль кроссплатформенной реализации времени.
//

#pragma once


// Подключаем:
#include "std.h"


// Аппаратная микро-пауза CPU для циклов активного ожидания (без переключения контекста):
#if (defined(__GNUC__) || defined(__clang__)) && (defined(__i386__) || defined(__x86_64__)) && !defined(__arm64ec__)
    #define Time_cpu_pause() __asm__ __volatile__("pause" ::: "memory")
#elif (defined(__arm__) && defined(__ARM_ARCH) && __ARM_ARCH >= 7) || defined(__aarch64__)
    #define Time_cpu_pause() __asm__ __volatile__("yield" ::: "memory")
#elif defined(__riscv) && (__riscv_xlen == 64 || __riscv_xlen == 32)
    #define Time_cpu_pause() __asm__ __volatile__(".insn i 0x0F, 0, x0, x0, 0x010" ::: "memory")
#elif defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
    #include <intrin.h>
    #define Time_cpu_pause() _mm_pause()
#elif defined(_MSC_VER) && (defined(_M_ARM) || defined(_M_ARM64))
    #include <intrin.h>
    #define Time_cpu_pause() __yield()
#else
    #define Time_cpu_pause() ((void)0)
#endif


// Объявление структур:
typedef struct TimeCurrent   TimeCurrent;    // Текущее время.
typedef struct TimeOffsetUTC TimeOffsetUTC;  // Смещение пояса UTC.


// Текущее время:
struct TimeCurrent {
    uint64_t ticks;
    uint32_t year;
    uint32_t month;
    uint32_t day;
    uint32_t hour;
    uint32_t min;
    uint32_t sec;
    uint32_t ms;
};


// Смещение пояса UTC:
struct TimeOffsetUTC {
    int32_t offset;
    int32_t hour;
    int32_t min;
};


// Получить наносекунды от старта программы:
uint64_t Time_ticks(void);

// Монотонный таймер высокого разрешения в секундах:
double Time_monotonic(void);

// Получить секунды:
double Time_time(uint64_t ticks);

// Получить миллисекунды:
double Time_time_ms(uint64_t ticks);

// Получить наносекунды:
uint64_t Time_time_ns(uint64_t ticks);

// Сон на заданное число наносекунд (высокая точность на Windows 10/11 и POSIX):
void Time_sleep_ns(uint64_t ns);

// Остановить выполнение кода на определенное время в секундах с дробной частью:
void Time_sleep(double seconds);

// Задержать выполнение кода на определенное время в секундах с дробной частью (большая точность чем у Time_sleep):
// Комбинированный sleep (по возможности) + active wait для докрутки ожидания в коде.
void Time_delay(double seconds);

// Возвращает время с начала Unix-эпохи в секундах (double) с точностью до мс:
double Time_now(double *x);

// Узнать у устройства смещение часового пояса:
TimeOffsetUTC Time_get_utc_offset(void);

// Получить дату и время:
TimeCurrent Time_get_current(bool local_time);

// Инициализация времени:
void Time_init(void);
