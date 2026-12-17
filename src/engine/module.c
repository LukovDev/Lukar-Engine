//
// module.c - Модуль, способствующий регистрации пользовательских модулей в движок.
//


// Подключаем:
#include <core/core.h>
#include "module.h"


// Глобальные переменные:
Array *g_ModuleArray = nullptr;


// Локальные переменные:
static bool _module_registry_init_ = false;


// Компаратор для qsort: сортировка по убыванию priority (от высокого к низкому):
static int _compare_modules_desc(const void *a, const void *b) {
    const Module *mod_a = (const Module*)a;
    const Module *mod_b = (const Module*)b;

    if (mod_a->priority > mod_b->priority) return -1;
    if (mod_a->priority < mod_b->priority) return 1;
    return 0;
}


// Зарегистрировать модуль (обычно вызывается макросом):
void Module_registry(const Module *module) {
    if (!module) return;

    if (!_module_registry_init_) {
        _module_registry_init_ = true;
        if (!g_ModuleArray) g_ModuleArray = Array_create(sizeof(Module), ARRAY_DEFAULT_CAPACITY);
    }
    Array_push(g_ModuleArray, module);
}


// Сортировка по приоритету (вызвать один раз перед start):
void Module_sort(void) {
    if (!g_ModuleArray) return;

    size_t count = Array_len(g_ModuleArray);
    if (count <= 1) return;

    Module *temp = mm_alloc(count * sizeof(Module));

    for (size_t i = 0; i < count; i++) {
        Module *m = (Module*)Array_get(g_ModuleArray, i);
        temp[i] = *m;
    }

    qsort(temp, count, sizeof(Module), _compare_modules_desc);

    Array *sorted_modules = Array_create(sizeof(Module), count);
    for (size_t i = 0; i < count; i++) {
        Array_push(sorted_modules, &temp[i]);
    }

    mm_free(temp);

    Array_destroy(&g_ModuleArray);
    g_ModuleArray = sorted_modules;
}


// Вызвать start() у всех модулей:
void Module_start(void) {
    if (!g_ModuleArray) return;
    size_t len = Array_len(g_ModuleArray);
    for (size_t i = 0; i < len; i++) {
        Module *m = (Module*)Array_get(g_ModuleArray, i);
        if (m && m->start) m->start();
    }
}


// Вызвать fixed_update() у всех модулей:
void Module_fixed_update(void) {
    if (!g_ModuleArray) return;
    size_t len = Array_len(g_ModuleArray);
    for (size_t i = 0; i < len; i++) {
        Module *m = (Module*)Array_get(g_ModuleArray, i);
        if (m && m->fixed_update) m->fixed_update();
    }
}


// Вызвать update() у всех модулей:
void Module_update(void) {
    if (!g_ModuleArray) return;
    size_t len = Array_len(g_ModuleArray);
    for (size_t i = 0; i < len; i++) {
        Module *m = (Module*)Array_get(g_ModuleArray, i);
        if (m && m->update) m->update();
    }
}


// Вызвать destroy() у всех модулей (в обратном порядке) и очистить массив:
void Module_destroy(void) {
    if (g_ModuleArray) {
        for (size_t i = Array_len(g_ModuleArray); i > 0; i--) {
            Module *m = (Module*)Array_get(g_ModuleArray, i - 1);
            if (m && m->destroy) m->destroy();
        }
        Array_destroy(&g_ModuleArray);
    }
    _module_registry_init_ = false;
}
