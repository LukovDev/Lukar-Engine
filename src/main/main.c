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


// Функция движка с главным циклом программы:
static void engine(void) {
    Window *window_1 = Window_create();
    Window *window_2 = Window_create();
    Window *window_3 = Window_create();

    Pixmap *icon = Pixmap_load("data/icons/logo2000.png", PIXMAP_RGBA);
    Window_set_icon(window_1, icon);
    Pixmap_destroy(&icon);

    window_1->scene.start = start;
    window_1->scene.destroy = destroy;
    window_1->scene.resize = resize;
    window_1->scene.show = show;
    window_1->scene.hide = hide;

    window_2->scene.start = start;
    window_2->scene.destroy = destroy;
    window_2->scene.resize = resize;
    window_2->scene.show = show;
    window_2->scene.hide = hide;

    window_3->scene.start = start;
    window_3->scene.destroy = destroy;
    window_3->scene.resize = resize;
    window_3->scene.show = show;
    window_3->scene.hide = hide;

    Window_open(window_1);
    // Window_open(window_2);
    // Window_open(window_3);

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            Window_handle_event(window_1, &event);
            Window_handle_event(window_2, &event);
            Window_handle_event(window_3, &event);
        }

        // Обрабатываем закрытие окон:
        if (window_1->vars.closing) Window_close(window_1);
        if (window_2->vars.closing) Window_close(window_2);
        if (window_3->vars.closing) Window_close(window_3);
        log_msg("time: %f\n", Time_monotonic());

        Time_delay(1.0 / 60.0);
    }

    Window_destroy(&window_1);
    Window_destroy(&window_2);
    Window_destroy(&window_3);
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
