#include "window_manager.h"
#include <iostream>
#include <algorithm>

/**
 * @brief Private constructor that initializes the WindowManager
 */
WindowManager::WindowManager() : window(nullptr), renderer(nullptr), currentMode(0), currentConstantMode(0) {
}

/**
 * @brief Destructor that cleans up window and renderer
 */
WindowManager::~WindowManager() {
    cleanup();
}

/**
 * @brief Gets the singleton instance of WindowManager
 * @return Reference to the WindowManager instance
 */
WindowManager& WindowManager::getInstance() {
    static WindowManager instance;
    return instance;
}

/**
 * @brief Creates and initializes the SDL window and renderer
 * @param title Window title
 * @return True if successful, false otherwise
 */
bool WindowManager::createWindow(const char* title) {
    // Create window with current mode dimensions
    
    int width = WINDOW_WIDTHS[currentMode];
    int height = WINDOW_HEIGHTS[currentMode];
    
    window = SDL_CreateWindow(
        title, width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
    );
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::cerr << "Renderer creation failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        window = nullptr;
        return false;
    }
    
    float scale = SCALE_FACTORS[currentMode];
    SDL_SetRenderScale(renderer, scale, scale);
    std::cout << "Driver: " << SDL_GetCurrentVideoDriver() << "\n";
    auto flags = SDL_GetWindowFlags(window);
    std::cout << "Flags: " << std::hex << flags << std::dec << "\n";

    std::cout << "Window created: " << width << "x" << height
              << " (Scale: " << scale << "x)" << std::endl;
    
    return true;
}

/**
 * @brief Cycles through the 3 proportional scaling modes
 */
void WindowManager::cycleScalingMode() {
    currentMode = (currentMode + 1) % 3;
    
    int newWidth = WINDOW_WIDTHS[currentMode];
    int newHeight = WINDOW_HEIGHTS[currentMode];
    float newScale = SCALE_FACTORS[currentMode];
    
    SDL_SetWindowSize(window, newWidth, newHeight);
    SDL_SetRenderScale(renderer, newScale, newScale);
    
    std::cout << "Proportional scaling mode changed to: " << newWidth << "x" << newHeight 
              << " (Scale: " << newScale << "x)" << std::endl;
}

/**
 * @brief Cycles through the 3 constant scaling modes
 */
void WindowManager::cycleConstantScalingMode() {
    currentConstantMode = (currentConstantMode + 1) % 3;
    
    // Get current window size
    int currentWidth, currentHeight;
    SDL_GetWindowSize(window, &currentWidth, &currentHeight);
    
    // Calculate scale factor that fits the logical space (1920x1080) into current window
    float baseScaleX = static_cast<float>(currentWidth) / 1920.0f;
    float baseScaleY = static_cast<float>(currentHeight) / 1080.0f;
    float baseScale = std::min(baseScaleX, baseScaleY);
    
    // Apply constant scaling factor on top of the base scale
    float constantScale = CONSTANT_SCALE_FACTORS[currentConstantMode];
    float finalScale = baseScale * constantScale;
    
    SDL_SetRenderScale(renderer, finalScale, finalScale);
    
    std::cout << "Constant scaling mode changed to: " << currentWidth << "x" << currentHeight 
              << " (Base: " << baseScale << "x, Constant: " << constantScale << "x, Final: " << finalScale << "x)" << std::endl;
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