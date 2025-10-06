#pragma once
#include <SDL3/SDL.h>

/**
 * @class WindowManager
 * @brief Singleton class that manages window with simple scaling modes
 *
 * The WindowManager handles window creation and provides 3 simple scaling modes
 * that can be cycled through. Uses singleton pattern to ensure only one
 * instance exists throughout the application.
 */
class WindowManager {
  public:
    /**
     * @brief Gets the singleton instance of WindowManager
     * @return Reference to the WindowManager instance
     */
    static WindowManager &getInstance();

    /**
     * @brief this is to be called by the server only to setup everything that
     * would normally be setup in createwindow()
     */
    void ServerInit();

    /** @brief Deleted copy constructor to enforce singleton pattern */
    WindowManager(const WindowManager &) = delete;

    /** @brief Deleted assignment operator to enforce singleton pattern */
    WindowManager &operator=(const WindowManager &) = delete;

    /**
     * @brief Creates and initializes the SDL window and renderer
     * @param title Window title
     * @return True if successful, false otherwise
     */
    bool createWindow(const char *title);

    /**
     * @brief Cycles through the 3 proportional scaling modes
     */
    void cycleScalingMode();

    /**
     * @brief Gets the SDL renderer
     * @return Pointer to the SDL renderer
     */
    SDL_Renderer *getRenderer() const { return renderer; }

    /**
     * @brief Gets the current scaling mode (0, 1, or 2)
     * @return Current scaling mode
     */
    int getCurrentMode() const { return currentMode; }

    /**
     * @brief Gets the current window width
     * @return Window width in pixels
     */
    static int getWindowWidth() { return WindowWidth; }

    /**
     * @brief Gets the current window height
     * @return Window height in pixels
     */
    static int getWindowHeight() { return WindowHeight; }

    /**
     * @brief Cleans up window and renderer resources
     */
    void cleanup();

  private:
    /** @brief Private constructor to enforce singleton pattern */
    WindowManager();

    /** @brief Private destructor to enforce singleton pattern */
    ~WindowManager();

    /** @brief details what scaling mode is used. 0 = pixel, 1 = percentage */
    int currentMode;

    /** @brief SDL window pointer */
    SDL_Window *window;

    /** @brief SDL renderer pointer */
    SDL_Renderer *renderer;

    /** @brief Proportional scaling modes: 0=1x, 1=0.75x, 2=0.5x */
    static int WindowHeight;

    static int WindowWidth;

    /** @brief Constant scaling modes: 0=1.0x, 1=1.5x, 2=2.0x */
    static constexpr float CONSTANT_SCALE_FACTORS[3] = {1.0f, 1.5f, 2.0f};
};