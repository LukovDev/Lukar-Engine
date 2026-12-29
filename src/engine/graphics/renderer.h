//
// renderer.h - Модуль рендерера. Ответственный за графику.
//

#pragma once


// Подключаем:
#include <core/core.h>
#include <SDL3/SDL.h>
#include "window.h"


// Перечисление:
typedef enum {
    RENDERER_AUTO = 0,
    RENDERER_VULKAN,
    RENDERER_DIRECT3D12,
    RENDERER_METAL,
    RENDERER_WEBGPU,
} RendererDriver;


// Объявление структур:
typedef struct Renderer Renderer;  // Рендерер.


// Рендерер:
struct Renderer {
    SDL_GPUShaderFormat formats;
    SDL_GPUDevice *device;
    RendererDriver driver;
    bool debug;
};


// Глобальные переменные:
extern Renderer g_Renderer;


// Инициализация рендерера:
bool Renderer_init(void);

// Уничтожение рендерера:
bool Renderer_destroy(void);

// Привязать окно к GPU (создаёт swapchain. Вызывается автоматически):
void Renderer_bind_window(Window *window);

// Отвязать окно от GPU (вызывается автоматически):
void Renderer_unbind_window(Window *window);
