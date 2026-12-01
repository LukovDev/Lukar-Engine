//
// input.c - Модуль ввода данных с окна.
//


// Подключаем:
#include <core/core.h>
#include "window.h"
#include "input.h"


static Input_Scancode ConvertScancode(SDL_Scancode scancode) {
    switch (scancode) {
        case SDL_SCANCODE_0: return K_0;
        case SDL_SCANCODE_1: return K_1;
        case SDL_SCANCODE_2: return K_2;
        case SDL_SCANCODE_3: return K_3;
        case SDL_SCANCODE_4: return K_4;
        case SDL_SCANCODE_5: return K_5;
        case SDL_SCANCODE_6: return K_6;
        case SDL_SCANCODE_7: return K_7;
        case SDL_SCANCODE_8: return K_8;
        case SDL_SCANCODE_9: return K_9;
        case SDL_SCANCODE_A: return K_a;
        case SDL_SCANCODE_B: return K_b;
        case SDL_SCANCODE_C: return K_c;
        case SDL_SCANCODE_D: return K_d;
        case SDL_SCANCODE_E: return K_e;
        case SDL_SCANCODE_F: return K_f;
        case SDL_SCANCODE_G: return K_g;
        case SDL_SCANCODE_H: return K_h;
        case SDL_SCANCODE_I: return K_i;
        case SDL_SCANCODE_J: return K_j;
        case SDL_SCANCODE_K: return K_k;
        case SDL_SCANCODE_L: return K_l;
        case SDL_SCANCODE_M: return K_m;
        case SDL_SCANCODE_N: return K_n;
        case SDL_SCANCODE_O: return K_o;
        case SDL_SCANCODE_P: return K_p;
        case SDL_SCANCODE_Q: return K_q;
        case SDL_SCANCODE_R: return K_r;
        case SDL_SCANCODE_S: return K_s;
        case SDL_SCANCODE_T: return K_t;
        case SDL_SCANCODE_U: return K_u;
        case SDL_SCANCODE_V: return K_v;
        case SDL_SCANCODE_W: return K_w;
        case SDL_SCANCODE_X: return K_x;
        case SDL_SCANCODE_Y: return K_y;
        case SDL_SCANCODE_Z: return K_z;

        case SDL_SCANCODE_KP_0: return K_KP_0;
        case SDL_SCANCODE_KP_1: return K_KP_1;
        case SDL_SCANCODE_KP_2: return K_KP_2;
        case SDL_SCANCODE_KP_3: return K_KP_3;
        case SDL_SCANCODE_KP_4: return K_KP_4;
        case SDL_SCANCODE_KP_5: return K_KP_5;
        case SDL_SCANCODE_KP_6: return K_KP_6;
        case SDL_SCANCODE_KP_7: return K_KP_7;
        case SDL_SCANCODE_KP_8: return K_KP_8;
        case SDL_SCANCODE_KP_9: return K_KP_9;
        case SDL_SCANCODE_KP_EXCLAM: return K_KP_EXCLAIM;
        case SDL_SCANCODE_KP_HASH: return K_KP_HASH;
        case SDL_SCANCODE_KP_AMPERSAND: return K_KP_AMPERSAND;
        case SDL_SCANCODE_KP_LEFTPAREN: return K_KP_LEFTPAREN;
        case SDL_SCANCODE_KP_RIGHTPAREN: return K_KP_RIGHTPAREN;
        case SDL_SCANCODE_KP_PERIOD: return K_KP_PERIOD;
        case SDL_SCANCODE_KP_DIVIDE: return K_KP_DIVIDE;
        case SDL_SCANCODE_KP_MULTIPLY: return K_KP_MULTIPLY;
        case SDL_SCANCODE_KP_MINUS: return K_KP_MINUS;
        case SDL_SCANCODE_KP_PLUS: return K_KP_PLUS;
        case SDL_SCANCODE_KP_ENTER: return K_KP_ENTER;
        case SDL_SCANCODE_KP_EQUALS: return K_KP_EQUALS;
        case SDL_SCANCODE_KP_COLON: return K_KP_COLON;
        case SDL_SCANCODE_KP_LESS: return K_KP_LESS;
        case SDL_SCANCODE_KP_GREATER: return K_KP_GREATER;
        case SDL_SCANCODE_KP_AT: return K_KP_AT;

        case SDL_SCANCODE_F1: return K_F1;
        case SDL_SCANCODE_F2: return K_F2;
        case SDL_SCANCODE_F3: return K_F3;
        case SDL_SCANCODE_F4: return K_F4;
        case SDL_SCANCODE_F5: return K_F5;
        case SDL_SCANCODE_F6: return K_F6;
        case SDL_SCANCODE_F7: return K_F7;
        case SDL_SCANCODE_F8: return K_F8;
        case SDL_SCANCODE_F9: return K_F9;
        case SDL_SCANCODE_F10: return K_F10;
        case SDL_SCANCODE_F11: return K_F11;
        case SDL_SCANCODE_F12: return K_F12;
        case SDL_SCANCODE_F13: return K_F13;
        case SDL_SCANCODE_F14: return K_F14;
        case SDL_SCANCODE_F15: return K_F15;

        case SDL_SCANCODE_BACKSPACE: return K_BACKSPACE;
        case SDL_SCANCODE_TAB: return K_TAB;
        case SDL_SCANCODE_CLEAR: return K_CLEAR;
        case SDL_SCANCODE_RETURN: return K_RETURN;
        case SDL_SCANCODE_PAUSE: return K_PAUSE;
        case SDL_SCANCODE_ESCAPE: return K_ESCAPE;
        case SDL_SCANCODE_SPACE: return K_SPACE;
        case SDL_SCANCODE_COMMA: return K_COMMA;
        case SDL_SCANCODE_MINUS: return K_MINUS;
        case SDL_SCANCODE_PERIOD: return K_PERIOD;
        case SDL_SCANCODE_SLASH: return K_SLASH;
        case SDL_SCANCODE_SEMICOLON: return K_SEMICOLON;
        case SDL_SCANCODE_EQUALS: return K_EQUALS;
        case SDL_SCANCODE_LEFTBRACKET: return K_LEFTBRACKET;
        case SDL_SCANCODE_BACKSLASH: return K_BACKSLASH;
        case SDL_SCANCODE_RIGHTBRACKET: return K_RIGHTBRACKET;
        case SDL_SCANCODE_DELETE: return K_DELETE;
        case SDL_SCANCODE_UP: return K_UP;
        case SDL_SCANCODE_DOWN: return K_DOWN;
        case SDL_SCANCODE_RIGHT: return K_RIGHT;
        case SDL_SCANCODE_LEFT: return K_LEFT;
        case SDL_SCANCODE_INSERT: return K_INSERT;
        case SDL_SCANCODE_HOME: return K_HOME;
        case SDL_SCANCODE_END: return K_END;
        case SDL_SCANCODE_PAGEUP: return K_PAGEUP;
        case SDL_SCANCODE_PAGEDOWN: return K_PAGEDOWN;
        case SDL_SCANCODE_NUMLOCKCLEAR: return K_NUMLOCK;
        case SDL_SCANCODE_CAPSLOCK: return K_CAPSLOCK;
        case SDL_SCANCODE_SCROLLLOCK: return K_SCROLLLOCK;
        case SDL_SCANCODE_RSHIFT: return K_RSHIFT;
        case SDL_SCANCODE_LSHIFT: return K_LSHIFT;
        case SDL_SCANCODE_RCTRL: return K_RCTRL;
        case SDL_SCANCODE_LCTRL: return K_LCTRL;
        case SDL_SCANCODE_RALT: return K_RALT;
        case SDL_SCANCODE_LALT: return K_LALT;
        case SDL_SCANCODE_RGUI: return K_RGUI;
        case SDL_SCANCODE_LGUI: return K_LGUI;
        case SDL_SCANCODE_MODE: return K_MODE;
        case SDL_SCANCODE_HELP: return K_HELP;
        case SDL_SCANCODE_PRINTSCREEN: return K_PRINTSCREEN;
        case SDL_SCANCODE_SYSREQ: return K_SYSREQ;
        case SDL_SCANCODE_MENU: return K_MENU;
        case SDL_SCANCODE_POWER: return K_POWER;

        // Other keys...

        case SDL_SCANCODE_UNKNOWN:
        default: return K_UNKNOWN;
    }
}


// Создать структуру мыши:
Input_MouseState* Input_MouseState_create(size_t max_keys) {
    Input_MouseState *ms = (Input_MouseState*)mm_calloc(1, sizeof(Input_MouseState));
    ms->max_keys = max_keys;
    ms->visible = true;
    ms->pressed = (bool*)mm_calloc(max_keys, sizeof(bool));
    ms->down    = (bool*)mm_calloc(max_keys, sizeof(bool));
    ms->up      = (bool*)mm_calloc(max_keys, sizeof(bool));
    return ms;
}


// Уничтожить структуру мыши:
void Input_MouseState_destroy(Input_MouseState **mouse_state) {
    if (!mouse_state || !*mouse_state) return;
    if ((*mouse_state)->pressed) mm_free((*mouse_state)->pressed);
    if ((*mouse_state)->down) mm_free((*mouse_state)->down);
    if ((*mouse_state)->up) mm_free((*mouse_state)->up);
    mm_free(*mouse_state);
    *mouse_state = nullptr;
}


// Создать структуру клавиатуры:
Input_KeyboardState* Input_KeyboardState_create(size_t max_keys) {
    Input_KeyboardState *kb = (Input_KeyboardState*)mm_calloc(1, sizeof(Input_KeyboardState));
    kb->max_keys = max_keys;
    kb->pressed = (bool*)mm_calloc(max_keys, sizeof(bool));
    kb->down    = (bool*)mm_calloc(max_keys, sizeof(bool));
    kb->up      = (bool*)mm_calloc(max_keys, sizeof(bool));
    return kb;
}


// Уничтожить структуру клавиатуры:
void Input_KeyboardState_destroy(Input_KeyboardState **keyboard_state) {
    if (!keyboard_state || !*keyboard_state) return;
    if ((*keyboard_state)->pressed) mm_free((*keyboard_state)->pressed);
    if ((*keyboard_state)->down) mm_free((*keyboard_state)->down);
    if ((*keyboard_state)->up) mm_free((*keyboard_state)->up);
    mm_free(*keyboard_state);
    *keyboard_state = nullptr;
}


// Создать структуру ввода:
Input* Input_create(
    void (*set_mouse_pos) (Window *self, int x, int y),
    void (*set_mouse_visible) (Window *self, bool visible)
) {
    Input *input = (Input*)mm_alloc(sizeof(Input));

    // Заполняем поля:
    input->mouse = Input_MouseState_create(8);  // Максимум 8 кнопок мыши.
    input->keyboard = Input_KeyboardState_create(INPUT_SCANCODE_COUNT);

    // Регистрируем функции:
    input->set_mouse_pos = set_mouse_pos;          // Функция зависит от окна.
    input->set_mouse_visible = set_mouse_visible;  // Функция зависит от окна.
    input->mouse_rel_rem_x = 0.0f;
    input->mouse_rel_rem_y = 0.0f;

    // Возвращаем:
    return input;
}


// Уничтожить структуру ввода:
void Input_destroy(Input **input) {
    if (!input || !*input) return;
    if ((*input)->mouse)    Input_MouseState_destroy(&(*input)->mouse);
    if ((*input)->keyboard) Input_KeyboardState_destroy(&(*input)->keyboard);
    mm_free(*input);
    *input = nullptr;
}


// Сбросить данные перед началом обработки событий:
void Input_clear(Window *self) {
    if (!self || !self->vars.input) return;

    // Получаем копию указателя на систему ввода:
    Input *input = self->vars.input;

    // Сброс состояний клавиатуры и мыши (обнуляем поля):
    input->mouse->rel = (Vec2i){0, 0};
    input->mouse->wheel = (Vec2f){0, 0};
    memset(input->mouse->down, 0, input->mouse->max_keys * sizeof(bool));
    memset(input->mouse->up,   0, input->mouse->max_keys * sizeof(bool));
    memset(input->keyboard->down, 0, input->keyboard->max_keys * sizeof(bool));
    memset(input->keyboard->up,   0, input->keyboard->max_keys * sizeof(bool));
}


// Обработать события ввода:
void Input_handler(Window *self, const SDL_Event *event) {
    if (!self || !event || !self->vars.input) return;

    // Получаем копию указателя на систему ввода:
    Input *input = self->vars.input;

    switch (event->type) {
        // Если окно потеряло фокус ввода, сбрасываем все зажатые клавиши и кнопки мыши (от случаев залипания ввода):
        case SDL_EVENT_WINDOW_FOCUS_LOST: {
            memset(input->keyboard->pressed, 0, input->keyboard->max_keys * sizeof(bool));
            memset(input->mouse->pressed,    0, input->mouse->max_keys * sizeof(bool));
            input->mouse->focused = false;
        } break;

        // Если мышь зашла в окно:
        case SDL_EVENT_WINDOW_MOUSE_ENTER: {
            input->mouse->focused = true;
        } break;

        // Если мышь покинула окно:
        case SDL_EVENT_WINDOW_MOUSE_LEAVE: {
            input->mouse->focused = false;
        } break;

        // Если мышь передвинулась:
        case SDL_EVENT_MOUSE_MOTION: {
            // SDL возвращает дробное перемещение, по этому не теряем его:
            input->mouse_rel_rem_x += event->motion.xrel;
            input->mouse_rel_rem_y += event->motion.yrel;
            int dx = (int)input->mouse_rel_rem_x, dy = (int)input->mouse_rel_rem_y;
            input->mouse_rel_rem_x -= (float)dx;
            input->mouse_rel_rem_y -= (float)dy;
            input->mouse->rel.x += dx;
            input->mouse->rel.y += dy;
            input->mouse->pos.x = (int)lroundf(event->motion.x);
            input->mouse->pos.y = (int)lroundf(event->motion.y);
        } break;

        // Если колёсико мыши провернулось:
        case SDL_EVENT_MOUSE_WHEEL: {
            input->mouse->wheel.x += event->wheel.x;
            input->mouse->wheel.y += event->wheel.y;
        } break;

        // Если нажимают кнопку мыши:
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            if (event->button.button >= 1 && (size_t)event->button.button <= input->mouse->max_keys) {
                input->mouse->pressed[event->button.button - 1] = true;
                input->mouse->down[event->button.button - 1] = true;
            }
        } break;

        // Если отпускают кнопку мыши:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            if (event->button.button >= 1 && (size_t)event->button.button <= input->mouse->max_keys) {
                input->mouse->pressed[event->button.button - 1] = false;
                input->mouse->up[event->button.button - 1] = true;
            }
        } break;

        // Если нажимают кнопку на клавиатуре:
        case SDL_EVENT_KEY_DOWN: {
            Input_Scancode scancode = ConvertScancode(event->key.scancode);
            if ((size_t)scancode < input->keyboard->max_keys) {
                if (!input->keyboard->pressed[scancode]) {
                    input->keyboard->pressed[scancode] = true;
                    input->keyboard->down[scancode] = true;
                }
            }
        } break;

        // Если отпускают кнопку на клавиатуре:
        case SDL_EVENT_KEY_UP: {
            Input_Scancode scancode = ConvertScancode(event->key.scancode);
            if ((size_t)scancode < input->keyboard->max_keys) {
                input->keyboard->pressed[scancode] = false;
                input->keyboard->up[scancode] = true;
            }
        } break;
    }
}


// -------- Мышь: --------


// Получить нажатые кнопки мыши:
bool* Input_get_mouse_pressed(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return nullptr;
    return self->vars.input->mouse->pressed;
}

// Получить нажатие кнопки мыши:
bool* Input_get_mouse_down(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return nullptr;
    return self->vars.input->mouse->down;
}

// Получить отжатие кнопки мыши:
bool* Input_get_mouse_up(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return nullptr;
    return self->vars.input->mouse->up;
}

// Получить смещение мыши за кадр:
Vec2i Input_get_mouse_rel(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return (Vec2i){0, 0};
    return self->vars.input->mouse->rel;
}

// Получить нахождение мыши над окном:
bool Input_get_mouse_focused(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return false;
    return self->vars.input->mouse->focused;
}

// Получить вращение колёсика мыши:
Vec2f Input_get_mouse_wheel(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return (Vec2f){0, 0};
    return self->vars.input->mouse->wheel;
}

// Установить позицию мыши:
void Input_set_mouse_pos(Window *self, int x, int y) {
    if (!self || !self->vars.input || !self->vars.input->set_mouse_pos) return;

    // Вызываем функцию, из реализации окна:
    self->vars.input->set_mouse_pos(self, x, y);
}

// Получить позицию мыши:
Vec2i Input_get_mouse_pos(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return (Vec2i){0, 0};
    return self->vars.input->mouse->pos;
}

// Установить видимость мыши:
void Input_set_mouse_visible(Window *self, bool visible) {
    if (!self || !self->vars.input || !self->vars.input->set_mouse_visible) return;

    // Вызываем функцию, из реализации окна:
    self->vars.input->set_mouse_visible(self, visible);
}

// Получить видимость мыши:
bool Input_get_mouse_visible(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return false;
    return self->vars.input->mouse->visible;
}

// Проверить, зажата ли какая-либо кнопка мыши:
bool Input_any_mouse_pressed(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return false;
    bool *md = Input_get_mouse_pressed(self);
    if (!md) return false;
    for (int i = 0; i < 8; i++) {
        if (md[i]) return true;
    }
    return false;
}

// Проверить, нажата ли какая-либо кнопка мыши:
bool Input_any_mouse_down(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return false;
    bool *md = Input_get_mouse_down(self);
    if (!md) return false;
    for (int i = 0; i < 8; i++) {
        if (md[i]) return true;
    }
    return false;
}

// Проверить, отжата ли какая-либо кнопка мыши:
bool Input_any_mouse_up(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->mouse) return false;
    bool *md = Input_get_mouse_up(self);
    if (!md) return false;
    for (int i = 0; i < 8; i++) {
        if (md[i]) return true;
    }
    return false;
}


// -------- Клавиатура: --------


// Получить зажатые клавиши клавиатуры:
bool* Input_get_key_pressed(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->keyboard) return nullptr;
    return self->vars.input->keyboard->pressed;
}

// Получить нажатие клавиши клавиатуры:
bool* Input_get_key_down(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->keyboard) return nullptr;
    return self->vars.input->keyboard->down;
}

// Получить отжатие клавиши клавиатуры:
bool* Input_get_key_up(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->keyboard) return nullptr;
    return self->vars.input->keyboard->up;
}

// Проверить, зажата ли какая-либо клавиша клавиатуры:
bool Input_any_key_pressed(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->keyboard) return false;
    bool *kd = Input_get_key_pressed(self);
    if (!kd) return false;
    for (int i = 0; i < INPUT_SCANCODE_COUNT; i++) {
        if (kd[i]) return true;
    }
    return false;
}

// Проверить, нажата ли какая-либо клавиша клавиатуры:
bool Input_any_key_down(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->keyboard) return false;
    bool *kd = Input_get_key_down(self);
    if (!kd) return false;
    for (int i = 0; i < INPUT_SCANCODE_COUNT; i++) {
        if (kd[i]) return true;
    }
    return false;
}

// Проверить, отжата ли какая-либо клавиша клавиатуры:
bool Input_any_key_up(Window *self) {
    if (!self || !self->vars.input || !self->vars.input->keyboard) return false;
    bool *kd = Input_get_key_up(self);
    if (!kd) return false;
    for (int i = 0; i < INPUT_SCANCODE_COUNT; i++) {
        if (kd[i]) return true;
    }
    return false;
}
