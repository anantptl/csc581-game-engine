#include "window_manager.h"
#include "Config.h"
#include <algorithm>
#include <iostream>

int WindowManager::WindowHeight = 1080;
int WindowManager::WindowWidth = 1920;

WindowManager::WindowManager()
    : window(nullptr), renderer(nullptr), currentMode(0) {}

WindowManager::~WindowManager() { cleanup(); }

WindowManager &WindowManager::getInstance() {
    static WindowManager instance;
    return instance;
}

void WindowManager::ServerInit() {
    SDL_Surface *dummy = SDL_CreateSurface(1, 1, SDL_PIXELFORMAT_ARGB32);
    // Adjust width, height, and pixel format as needed.
    renderer = SDL_CreateSoftwareRenderer(dummy);
    currentMode = (currentMode + 1) % 2;

    int numDisplays;
    GridPair windowSize = Config::getInstance().getWindowSize();

    // TODO: Make this machine agnostic
    WindowWidth = 1920;
    WindowHeight = 1080;
}

bool WindowManager::createWindow(const char *title) {
    currentMode = (currentMode + 1) % 2;

    int numDisplays;

    GridPair windowSize = Config::getInstance().getWindowSize();

    SDL_DisplayID *displays = SDL_GetDisplays(&numDisplays);
    const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(displays[0]);
    if (dm == nullptr || windowSize.x != 0) {
        WindowWidth = windowSize.x;
        WindowHeight = windowSize.y;
    } else {
        WindowWidth = dm->w;
        WindowHeight = dm->h;
    }

    int width = WindowWidth;
    int height = WindowHeight;

    window =
        SDL_CreateWindow(title, width / 2, height / 2,
                         SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        return false;
    }

    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::cerr << "Renderer creation failed: " << SDL_GetError()
                  << std::endl;
        SDL_DestroyWindow(window);
        window = nullptr;
        return false;
    }

    std::cout << "Driver: " << SDL_GetCurrentVideoDriver() << "\n";
    auto flags = SDL_GetWindowFlags(window);
    std::cout << "Flags: " << std::hex << flags << std::dec << "\n";

    std::cout << "Window created: " << width << "x" << height << std::endl;

    return true;
}

void WindowManager::cycleScalingMode() {
    if (currentMode == 0) {
        currentMode = 1;
        SDL_SetRenderLogicalPresentation(renderer, WindowWidth, WindowHeight,
                                         SDL_LOGICAL_PRESENTATION_LETTERBOX);
        std::cout << "Switched to percentage scaling mode." << std::endl;
    } else {
        currentMode = 0;
        std::cout << "Switched to pixel scaling mode." << std::endl;
        SDL_SetRenderLogicalPresentation(renderer, 0, 0,
                                         SDL_LOGICAL_PRESENTATION_DISABLED);
    }
}

void WindowManager::cleanup() {
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
}