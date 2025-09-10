#include "window_manager.h"
#include <algorithm>
#include <iostream>
#include "Config.h"

int WindowManager::WindowHeight = 1080;
int WindowManager::WindowWidth = 1920;

/**
 * @brief Private constructor that initializes the WindowManager
 */
WindowManager::WindowManager()
    : window(nullptr), renderer(nullptr), currentMode(0) {}

/**
 * @brief Destructor that cleans up window and renderer
 */
WindowManager::~WindowManager() { cleanup(); }

/**
 * @brief Gets the singleton instance of WindowManager
 * @return Reference to the WindowManager instance
 */
WindowManager &WindowManager::getInstance() {
    static WindowManager instance;
    return instance;
}

/**
 * @brief Creates and initializes the SDL window and renderer
 * @param title Window title
 * @return True if successful, false otherwise
 */
bool WindowManager::createWindow(const char *title) {
    currentMode = (currentMode + 1) % 2;

    int numDisplays;

    GridPair windowSize = Config::getInstance().getWindowSize();

    SDL_DisplayID *displays = SDL_GetDisplays(&numDisplays);
    const SDL_DisplayMode *dm = SDL_GetCurrentDisplayMode(displays[0]);
    /**
     * @brief Create window with current mode dimensions
     */
    if (dm == nullptr || windowSize.x != 0){
        /**
         * @brief Fallback to default resolution if getting display mode fails
         */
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

/**
 * @brief Cycle between pixel vs percentage scaling modes
 */
void WindowManager::cycleScalingMode() {
    if (currentMode == 0) {
        /**
         * @brief Switch to percentage scaling
         */
        currentMode = 1;
        SDL_SetRenderLogicalPresentation(renderer, WindowWidth, WindowHeight,
                                         SDL_LOGICAL_PRESENTATION_LETTERBOX);
        std::cout << "Switched to percentage scaling mode." << std::endl;
    } else {
        /**
         * @brief Switch to pixel scaling
         */
        currentMode = 0;
        std::cout << "Switched to pixel scaling mode." << std::endl;
        SDL_SetRenderLogicalPresentation(renderer, 0, 0,
                                         SDL_LOGICAL_PRESENTATION_DISABLED);
    }
}

/**
 * @brief Cleans up window and renderer resources
 */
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