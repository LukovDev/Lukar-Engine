//
// main.c - Основной файл программы.
//


// Подключаем:
#include <core/core.h>


// Точка входа в программу:
int main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) {
    core_init();
    Logger_enable();  // Включаем логирование.

    // Вывод сообщения:
    const char* hello = core_version();
    log_msg("%s core version!\n", hello);

    core_destroy();
    return 0;
}
