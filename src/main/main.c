//
// main.c - Основной файл программы.
//


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>


// Вывести сводки:
static void print_start_info(void) {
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
}


// Вывести конечные сводки:
static void print_end_info(void) {
    log_msg(
        "[I] MM [Used: %g kb | Real: %zu b | Abs: %zu b | Count: %zu]\n",
        mm_get_used_size_kb(), mm_get_used_size(),
        mm_get_absolute_used_size(), mm_get_allocated_blocks()
    );
    if (mm_get_used_size() > 0) log_msg("[W] Memory leak!\n");
}


static void start(Window *self) {
    log_msg("start called! [%d]\n", Window_get_id(self));
    Window_set_title(self, "My window is %d", Window_get_id(self));
}


static void destroy(Window *self) {
    log_msg("destroy called! [%d]\n", Window_get_id(self));
}


static void resize(Window *self, int width, int height) {
    log_msg("resize called! [%d] %d %d\n", Window_get_id(self), width, height);
}


static void show(Window *self) {
    log_msg("show called! [%d]\n", Window_get_id(self));
}


static void hide(Window *self) {
    log_msg("hide called! [%d]\n", Window_get_id(self));
}


static void create_window(Array *pool) {
    Window *window = Window_create();
    window->scene.start = start;
    window->scene.destroy = destroy;
    window->scene.resize = resize;
    window->scene.show = show;
    window->scene.hide = hide;
    Array_push(pool, &window);
}


// Функция движка с главным циклом программы:
static void engine(void) {
    Array *window_pool = Array_create(sizeof(Window*), ARRAY_DEFAULT_CAPACITY);

    create_window(window_pool);

    for (size_t i=0; i < Array_len(window_pool); i++) {
        Window *window = (Window*)Array_get_ptr(window_pool, i);
        Window_set_visible(window, false);
        Window_open(window);
        Window_set_size(window, 128, 128);
        Window_set_position(window, ((i % 5)+1) * 128, ((i / 5)+1) * 128);
        Window_set_visible(window, true);
    }

    bool running = true;
    while (running) {
        for (size_t i=0; i < Array_len(window_pool); i++) {
            Window *window = (Window*)Array_get_ptr(window_pool, i);
            Input_clear(window);
        }
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            for (size_t i=0; i < Array_len(window_pool); i++) {
                Window *window = (Window*)Array_get_ptr(window_pool, i);
                if (!window) continue;
                Window_handle_event(window, &event);
            }
        }

        // Обрабатываем закрытие окон:
        for (size_t i=0; i < Array_len(window_pool); i++) {
            Window *window = (Window*)Array_get_ptr(window_pool, i);
            if (window && window->vars.closing) {
                Window_close(window);
                Window_destroy(&window);
                Array_remove(window_pool, i, nullptr);
            }
        }
        if (Array_len(window_pool) == 0) running = false;

        Time_delay(1.0 / 60.0);
    }

    for (size_t i=0; i < Array_len(window_pool); i++) {
        Window *window = (Window*)Array_get_ptr(window_pool, i);
        Window_destroy(&window);
    }

    Array_destroy(&window_pool);
}


// Точка входа в программу:
int main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) {
    core_init();
    graphics_init();
    Logger_enable();
    print_start_info();

    engine();

    graphics_destroy();
    core_destroy();
    print_end_info();
    return 0;
}
