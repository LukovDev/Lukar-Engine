//
// editor.c - Модуль редактора движка.
//


// Подключаем:
#include <core/core.h>
#include <graphics/graphics.h>
#include <engine/engine.h>


// Регистрируем модуль:
MODULE_REGISTRY(9999);


static uint32_t win_id = 0;


// Вызывается один раз при запуске движка:
static void start(void) {
    log_msg("EDITOR start func!\n");
    Window *window = Engine_create_window();
    Window_set_visible(window, false);
    Window_open(window);
    win_id = window->vars.id;
    Window_set_title(window, "Lukar Engine | Editor");
    Window_set_visible(window, true);
}


// Вызывается в цикле:
static void update(void) {
    // log_msg("EDITOR update func!\n");
    Window *window = Engine_get_window_by_id(win_id);
    if (window) {
        if (Input_get_key_down(window)[K_f]) Window_set_fullscreen(window, !Window_get_fullscreen(window));
        if (Input_get_key_down(window)[K_c]) Window_close(window);
        if (Input_get_key_down(window)[K_n]) {
            Engine_create_window();
        }

        static int x = 0;
        static bool swit = false;
        if (x > 1920-1920/2) swit = true;
        if (x <= 0) swit = false;
        if (swit) x--;
        else x++;
        if (window && Input_get_key_down(window)[K_e]) Engine_exit();
        Window_set_position(window, x, 1080-520-1080/4);
    }
}


// Вызывается при закрытии движка:
static void destroy(void) {
    log_msg("EDITOR destroy func!\n");
}
