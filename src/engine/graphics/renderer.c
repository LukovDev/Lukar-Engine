//
// renderer.c - Модуль рендерера. Ответственный за графику.
//


// Подключаем:
#include <core/core.h>
#include <SDL3/SDL.h>
#include "window.h"
#include "renderer.h"


// Локальные переменные:
static bool _init_ = false;


// Глобальные переменные:
Renderer g_Renderer = {
    .formats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL,
    .device = nullptr,
    .driver = RENDERER_AUTO,
    .debug = false,
};


// Инициализация рендерера:
bool Renderer_init(void) {
    if (_init_) return false;

    // Создаём GPU-устройство:
    const char *driver;
    switch (g_Renderer.driver) {
        case RENDERER_VULKAN:     { driver = "vulkan";     } break;
        case RENDERER_DIRECT3D12: { driver = "direct3d12"; } break;
        case RENDERER_METAL:      { driver = "metal";      } break;
        case RENDERER_WEBGPU:     { driver = "webgpu";     } break;
        case RENDERER_AUTO:
        default: { driver = nullptr; } break;
    }

    g_Renderer.device = SDL_CreateGPUDevice(g_Renderer.formats, true, driver);
    if (!g_Renderer.device) {
        log_msg("[E] SDL_CreateGPUDevice: %s\n", SDL_GetError());
        return false;
    }

    if (g_Renderer.debug) log_msg("renderer init\n");

    _init_ = true;
    return true;
}


// Уничтожение рендерера:
bool Renderer_destroy(void) {
    if (!_init_) return false;

    // Уничтожаем GPU устройство:
    if (g_Renderer.device) {
        SDL_DestroyGPUDevice(g_Renderer.device);
        g_Renderer.device = nullptr;
    }

    if (g_Renderer.debug) log_msg("renderer destroy\n");

    // Обнуляем структуру рендерера:
    g_Renderer = (Renderer){};
    _init_ = false;
    return true;
}


// Привязать окно к GPU (создаёт swapchain. Вызывается автоматически):
void Renderer_bind_window(Window *window) {
    if (!_init_ || !g_Renderer.device || !window) return;
    if (!SDL_ClaimWindowForGPUDevice(g_Renderer.device, window->vars.app)) {
        log_msg("[E] SDL_ClaimWindowForGPUDevice: %s\n", SDL_GetError());
    }

    // TODO переработать:

    // Сразу после SDL_ClaimWindowForGPUDevice(device, window):
    SDL_GPUPresentMode present_mode = SDL_GPU_PRESENTMODE_IMMEDIATE ;

    // Проверяем, поддерживает ли драйвер/ОС работу без VSync
    if (SDL_WindowSupportsGPUPresentMode(g_Renderer.device, window->vars.app, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
        present_mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
    } else if (SDL_WindowSupportsGPUPresentMode(g_Renderer.device, window->vars.app, SDL_GPU_PRESENTMODE_MAILBOX)) {
        // Запасной вариант (Fast Sync / тройная буферизация без разрывов)
        present_mode = SDL_GPU_PRESENTMODE_MAILBOX;
    }

    if (!SDL_SetGPUSwapchainParameters(g_Renderer.device, window->vars.app, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, present_mode)) {
        log_msg("Не удалось изменить параметры swapchain: %s\n", SDL_GetError());
    }
}


// Отвязать окно от GPU (вызывается автоматически):
void Renderer_unbind_window(Window *window) {
    if (!_init_ || !g_Renderer.device || !window) return;
    SDL_ReleaseWindowFromGPUDevice(g_Renderer.device, window->vars.app);
}
