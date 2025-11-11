// this file was created with minor AI Assistance

#ifndef GRAVITYGAME_INPUT_H
#define GRAVITYGAME_INPUT_H

#include <SDL3/SDL.h>

/**
 * @enum KeyID
 * @brief Enumeration of abstract game input keys
 *
 * Defines abstract key identifiers that map to physical keyboard keys.
 * This allows for remappable controls and game-specific input concepts.
 */
enum KeyID {
    UP,             /**< Up movement key */
    DOWN,           /**< Down movement key */
    LEFT,           /**< Left movement key */
    RIGHT,          /**< Right movement key */
    JUMP,           /**< Jump action key */
    SPAWN,          /**< Spawn entity key */
    SCALE,          /**< Proportional scale window key */
    CONSTANT_SCALE, /**< Constant scale window key */
    PAUSE_TOGGLE,   /**< Toggle pause/resume timeline */
    SPEED_INC,      /**< Increase time scale (e.g., arrow up) */
    SPEED_DEC       /**< Decrease time scale (e.g., arrow down) */
};

/**
 * @struct MouseState
 * @brief Window-relative mouse state snapshot.
 */
struct MouseState {
    float x{0.0f};
    float y{0.0f};
    SDL_MouseButtonFlags buttons{0};
};

/**
 * @class inputHandler
 * @brief Handles keyboard input with abstract key mapping
 *
 * Provides an abstraction layer for keyboard input, allowing game logic
 * to use abstract concepts (like "UP" or "SPAWN") instead of specific
 * physical keys. Maps abstract keys to SDL scan codes.
 */
class inputHandler {
  public:
    /**
     * @brief Default constructor
     */
    inputHandler();

    /**
     * @brief Destructor
     */
    ~inputHandler();

    /**
     * @brief Checks if a specific abstract key is currently pressed
     * @param key The abstract key ID to check
     * @return True if the key is pressed, false otherwise
     *
     * Maps the abstract key ID to the corresponding SDL scan code
     * and returns the current state from SDL_GetKeyboardState.
     */
    bool keyPressed(KeyID key);

    /**
     * @brief Checks if a specific abstract key is currently released
     * @param key The abstract key ID to check
     * @return True if the key is released, false otherwise
     *
     * Returns the opposite of keyPressed() for the given key.
     */
    bool keyReleased(KeyID key);

    /**
     * Get current window-relative mouse state from SDL_GetMouseState.
     */
    MouseState getMouseState() const;

    /**
     * Check if a specific mouse button is pressed (e.g., SDL_BUTTON_LEFT).
     */
    bool mouseButtonDown(Uint8 button) const;
};

#endif // GRAVITYGAME_INPUT_H