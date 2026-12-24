//
// time.c - Модуль кроссплатформенной реализации времени.
//


// Подключаем:
#include "std.h"
#include <time.h>
#include "time.h"

#if defined(_WIN32) || defined(_WIN64)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
        #define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
    #endif
    static LARGE_INTEGER _qpc_freq_ = {0};
#else
    #include <sys/time.h>
    #include <unistd.h>
#endif


// Локальные переменные:
static uint64_t _start_ns_ = 0;
static bool _init_ = false;


// Возвращает монотонные наносекунды от старта системы:
static uint64_t _raw_ns_(void) {
    if (!_init_) return 0;
    #if defined(_WIN32) || defined(_WIN64)
        if (_qpc_freq_.QuadPart == 0) {
            QueryPerformanceFrequency(&_qpc_freq_);
        }
        LARGE_INTEGER counter;
        QueryPerformanceCounter(&counter);
        uint64_t c = (uint64_t)counter.QuadPart;
        uint64_t f = (uint64_t)_qpc_freq_.QuadPart;
        // Безопасное вычисление (c * 1e9) / f без переполнения 64 бит:
        return (c / f) * 1'000'000'000ULL + ((c % f) * 1'000'000'000ULL) / f;
    #else
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return (uint64_t)ts.tv_sec * 1'000'000'000ULL + (uint64_t)ts.tv_nsec;
    #endif
}


// Получить наносекунды от старта программы:
uint64_t Time_ticks(void) {
    if (!_init_) return 0;
    return _raw_ns_() - _start_ns_;  // Хватит на 584 года от старта программы.
}


// Монотонный таймер высокого разрешения в секундах:
double Time_monotonic(void) {
    if (!_init_) return 0.0;
    return (double)Time_ticks() / 1'000'000'000.0;
}


// Получить секунды от старта программы:
double Time_time(uint64_t ticks) {
    if (!_init_) return 0.0;
    uint64_t now = Time_ticks();
    if (now <= ticks) return 0.0;
    return (double)(now - ticks) / 1'000'000'000.0;
}


// Получить миллисекунды от старта программы:
double Time_time_ms(uint64_t ticks) {
    if (!_init_) return 0.0;
    uint64_t now = Time_ticks();
    if (now <= ticks) return 0.0;
    return (double)(now - ticks) / 1'000'000.0;
}


// Получить наносекунды:
uint64_t Time_time_ns(uint64_t ticks) {
    if (!_init_) return 0;
    uint64_t now = Time_ticks();
    if (now <= ticks) return 0;
    return now - ticks;
}


// Сон на заданное число наносекунд (высокая точность на Windows 10/11 и POSIX):
void Time_sleep_ns(uint64_t ns) {
    if (ns == 0) return;
    #if defined(_WIN32) || defined(_WIN64)
        // Создаем высокоточный таймер один раз на поток (thread_local в C23):
        static thread_local HANDLE timer = nullptr;
        if (timer == nullptr) {
            timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
            if (timer == nullptr) {
                timer = CreateWaitableTimerW(nullptr, TRUE, nullptr);
            }
        }
        if (timer != nullptr) {
            LARGE_INTEGER due;
            // Отрицательное значение означает относительное время в интервалах по 100 нс:
            due.QuadPart = -(LONGLONG)(ns / 100);
            if (due.QuadPart < 0) {
                SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
                WaitForSingleObject(timer, INFINITE);
            }
        } else {
            Sleep((DWORD)(ns / 1'000'000ULL));
        }
    #else
        struct timespec ts;
        ts.tv_sec  = (time_t)(ns / 1'000'000'000ULL);
        ts.tv_nsec = (long)(ns % 1'000'000'000ULL);
        nanosleep(&ts, nullptr);
    #endif
}


// Остановить выполнение кода на определенное время в секундах с дробной частью:
void Time_sleep(double seconds) {
    if (seconds <= 0.0) { return; }
    Time_sleep_ns((uint64_t)(seconds * 1'000'000'000.0));
}


// Задержать выполнение кода на определенное время в секундах с дробной частью (большая точность чем у Time_sleep):
// Комбинированный sleep (по возможности) + active wait для докрутки ожидания в коде.
void Time_delay(double seconds) {
    if (seconds <= 0.0) return;
    // Задержка переключения со сна в разных системах:
    #if defined(_WIN32) || defined(_WIN64)
        const uint64_t OS_TICK_NS = 2'000'000ULL;  // 2 мс.
    #else
        const uint64_t OS_TICK_NS = 1'000'000ULL;  // 1 мс.
    #endif

    uint64_t start  = Time_ticks();
    uint64_t wait   = (uint64_t)(seconds * 1'000'000'000.0);
    uint64_t target = start + wait;

    if (wait > OS_TICK_NS) {
        Time_sleep_ns(wait - OS_TICK_NS);
    }
    while (Time_ticks() < target) {
        Time_cpu_pause();
    }
}


// Возвращает время с начала Unix-эпохи в секундах (double) с точностью до мс:
double Time_now(double *x) {
    double result;
    #if defined(_WIN32) || defined(_WIN64)
        FILETIME ft;
        ULARGE_INTEGER uli;
        GetSystemTimeAsFileTime(&ft);
        uli.LowPart  = ft.dwLowDateTime;
        uli.HighPart = ft.dwHighDateTime;
        // Вычитаем разницу между 1601 и 1970 годами (в 100-нс интервалах):
        result = (double)(uli.QuadPart - 116'444'736'000'000'000ULL) / 10'000'000.0;
    #else
        struct timeval tv;
        gettimeofday(&tv, nullptr);
        result = (double)tv.tv_sec + (double)tv.tv_usec / 1e6;
    #endif
    if (x != nullptr) { *x = result; }
    return result;
}


// Узнать у устройства смещение часового пояса:
TimeOffsetUTC Time_get_utc_offset(void) {
    // Вычисляем:
    time_t now = time(nullptr);
    struct tm gmt;
    struct tm loc;
    #if defined(_WIN32)
        gmtime_s(&gmt, &now);
        localtime_s(&loc, &now);
    #else
        gmtime_r(&now, &gmt);
        localtime_r(&now, &loc);
    #endif
    gmt.tm_isdst = loc.tm_isdst;
    time_t gmt_sec = mktime(&gmt);
    time_t loc_sec = mktime(&loc);

    // Сохраняем и возвращаем:
    TimeOffsetUTC offset_utc;
    int32_t offset = (int32_t)difftime(loc_sec, gmt_sec);
    offset_utc.offset = offset;
    offset_utc.hour = offset / 3600;
    offset_utc.min = (abs(offset) % 3600) / 60;
    return offset_utc;
}


// Получить дату и время:
static inline bool _Time_is_leap_(int year) { return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0); }
TimeCurrent Time_get_current(bool local_time) {
    TimeCurrent result;

    // Получаем часовой пояс устройства:
    int32_t offset_utc = Time_get_utc_offset().offset;
    double unix_time = Time_now(nullptr);

    // Целые секунды и миллисекунды:
    uint64_t utc_sec = (uint64_t)unix_time;
    double frac = unix_time - (double)utc_sec;
    if (frac < 0) frac = 0;  // На всякий.

    // Считаем:
    uint64_t total_sec = utc_sec;
    if (local_time) { total_sec = (uint64_t)((int64_t)total_sec + offset_utc); }
    result.ticks = total_sec;  // Целые секунды (всего тиков).
    result.ms = (uint32_t)(frac * 1000.0);  // Миллисекунды.
    result.sec = total_sec % 60;  // Секунды.
    total_sec /= 60;
    result.min = total_sec % 60;  // Минуты.
    total_sec /= 60;
    result.hour = total_sec % 24;  // Часы.
    total_sec /= 24;

    // Определяем год:
    result.year = 1970;
    uint32_t days = total_sec;
    int cycles400 = days / 146097;
    result.year += cycles400 * 400;
    days -= (uint32_t)cycles400 * 146097;
    while (true) {
        uint32_t dy = _Time_is_leap_(result.year) ? 366 : 365;
        if (days < dy) break;
        days -= dy;
        result.year++;
    }

    // Определяем месяц и день:
    static const uint32_t mdays_norm[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    static const uint32_t mdays_leap[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const uint32_t *md = _Time_is_leap_(result.year) ? mdays_leap : mdays_norm;
    result.month = 1;
    for (int i = 0; i < 12; i++) {
        if (days < md[i]) break;
        days -= md[i];
        result.month++;
    }
    result.day = days + 1;

    // Возвращаем время:
    return result;
}


// Инициализация времени:
void Time_init(void) {
    if (_init_) return;
    _init_ = true;
    _start_ns_ = _raw_ns_();
    #if defined(_WIN32)
        _tzset();
    #else
        tzset();
    #endif
}
