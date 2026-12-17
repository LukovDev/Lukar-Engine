//
// module.h - Модуль, способствующий регистрации пользовательских модулей в движок.
//

#pragma once


// Подключаем:
#include <core/core.h>


// Объявление структур:
typedef struct Module Module;  // Модуль.


// Модуль:
struct Module {
    void (*start)(void);         // Вызывается перед главным циклом.
    void (*fixed_update)(void);  // Вызывается в главном цикле с фиксированным шагом обновления.
    void (*update)(void);        // Вызывается в главном цикле.
    void (*destroy)(void);       // Вызывается после главного цикла.
    size_t priority;             // Приоритет модуля. Выше = важнее. Вызывается перед менее приоритетными модулями.
};


// Глобальные переменные:
extern Array *g_ModuleArray;


// Зарегистрировать модуль (обычно вызывается макросом):
void Module_registry(const Module *module);

// Сортировка по приоритету (вызвать один раз перед start):
void Module_sort(void);

// Вызвать start() у всех модулей:
void Module_start(void);

// Вызвать fixed_update() у всех модулей:
void Module_fixed_update(void);

// Вызвать update() у всех модулей:
void Module_update(void);

// Вызвать destroy() у всех модулей (в обратном порядке) и очистить массив:
void Module_destroy(void);


// Зарегистрировать модуль (создаст функцию которая зарегистрирует модуль до функции main):
#define _CONCAT_IMPL(a, b) a##b
#define _CONCAT(a, b) _CONCAT_IMPL(a, b)
#define MODULE_REG(...) \
    static const Module _CONCAT(__mod_data_, __LINE__) = __VA_ARGS__; \
    __attribute__((constructor)) \
    static void _CONCAT(__auto_reg_, __LINE__)(void) { \
        Module_registry(&_CONCAT(__mod_data_, __LINE__)); \
    }


// Зарегистрировать модуль (короче и проще чем MODULE_REG() но требует реализации static void start, update, destroy):
#define MODULE_REGISTRY(prio) \
    static void start(void); \
    static void fixed_update(void); \
    static void update(void); \
    static void destroy(void); \
    MODULE_REG({ start, fixed_update, update, destroy, prio })
