//
// main.c - Основной файл программы.
//


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>
#include <engine/engine.h>


// Точка входа в программу:
int main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) {
    // Инициализируем модули:
    core_init();
    graphics_init();
    Logger_enable();

    // Выводим системную информацию:
    CpuInfo cpu_info = Info_get_cpu();
    MemInfo mem_info = Info_get_mem();
    log_msg("[I] core version: %s\n", core_version());
    log_msg("[I] CWD: \"%s\"\n", Files_get_cwd(nullptr, 0));
    log_msg("[I] CPU Model: \"%s\"\n", cpu_info.model);
    log_msg("[I] CPU Arch: \"%s\"\n", Info_get_cpu_arch_name(cpu_info.arch));
    log_msg("[I] Threads: %d\n", cpu_info.threads);
    log_msg("[I] Total RAM: %zu MB\n", mem_info.total / 1024 / 1024);
    log_msg("[I] Free RAM: %zu MB\n", mem_info.free / 1024 / 1024);
    log_msg("[I] Used RAM: %zu MB\n", mem_info.used / 1024 / 1024);
    log_msg(
        "[I] MM [Used: %g kb | Real: %zu b | Abs: %zu b | Count: %zu]\n",
        mm_get_used_size_kb(), mm_get_used_size(),
        mm_get_absolute_used_size(), mm_get_allocated_blocks()
    );

    // Запускаем движок:
    Engine_run();

    // Освобождаем модули:
    graphics_destroy();
    core_destroy();

    // Выводим логи:
    log_msg(
        "[I] MM [Used: %g kb | Real: %zu b | Abs: %zu b | Count: %zu]\n",
        mm_get_used_size_kb(), mm_get_used_size(),
        mm_get_absolute_used_size(), mm_get_allocated_blocks()
    );
    if (mm_get_used_size() > 0) {
        log_msg("[W] Memory leak!\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
