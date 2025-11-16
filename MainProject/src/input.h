// this file was created with minor AI Assistance

#ifndef GRAVITYGAME_INPUT_H
#define GRAVITYGAME_INPUT_H

#include <SDL3/SDL.h>
#include <map>
#include <vector>

// Forward declaration
class EventManager;

/**
 * @enum KeyID
 * @brief Enumeration of abstract game input keys
 *
 * Defines abstract key identifiers that map to physical keyboard keys.
 * This allows for remappable controls and game-specific input concepts.
 */
enum KeyID {
    UP,                 /**< Up movement key */
    DOWN,               /**< Down movement key */
    LEFT,               /**< Left movement key */
    RIGHT,              /**< Right movement key */
    BOOST,              /**< Boost action key (Left Shift + W) */
    ULTRA_BOOST,        /**< Ultra boost action key (Left Shift + W + Spacebar) */
    SPAWN,              /**< Spawn entity key */
    SCALE,              /**< Proportional scale window key */
    CONSTANT_SCALE,     /**< Constant scale window key */
    PAUSE_TOGGLE,       /**< Toggle pause/resume timeline */
    SPEED_INC,          /**< Increase time scale (e.g., arrow up) */
    SPEED_DEC,          /**< Decrease time scale (e.g., arrow down) */

    // Replay controls
    START_RECORDING,       /**< Start the recording of the replay */
    STOP_RECORDING,         /**< End the recording of the replay */
    PLAY_REPLAY,           /**< Play replay */
    QUIT_REPLAY,           /**< Quit replay */
    REWIND_REPLAY,         /**< Rewind replay */
    FAST_FORWARD_REPLAY    /**< Fast-forward replay */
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
  private:
    static constexpr int KEY_COUNT = FAST_FORWARD_REPLAY + 1;
    
    // Track previous key states for detecting press events
    bool previousKeyStates_[KEY_COUNT]{false};
    
    // Track previous mouse state for detecting changes
    SDL_MouseButtonFlags previousMouseButtons_{0};
    float previousMouseX_{0.0f};
    float previousMouseY_{0.0f};

    // Map of combination keys to their component keys
    // When a combination is active, its component keys are suppressed
    std::map<KeyID, std::vector<KeyID>> combinationComponents_;
    
    // Optional EventManager for emitting input events
    EventManager* eventManager_{nullptr};

    /**
     * @brief Initialize the combination components map
     * Defines which keys are components of which combinations
     */
    void initializeCombinations();

    /**
     * @brief Check if a combination key is active based on raw keyboard state
     * @param combinationKey The combination key to check
     * @param keyboardState The current keyboard state
     * @return True if the combination is active
     */
    bool checkCombinationActive(KeyID combinationKey,
                                const bool *keyboardState) const;

    /**
     * @brief Find the most specific active combination
     * @param keyboardState The current keyboard state
     * @return The most specific active combination key, or invalid if none
     */
    KeyID findMostSpecificActiveCombination(const bool *keyboardState) const;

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
     * @brief Checks if all keys in a combination are simultaneously pressed
     * @param keys Vector of KeyID values representing the combination
     * @return True if all keys in the combination are pressed, false otherwise
     *
     * Generic method to check for simultaneous button combinations.
     * Example: keysPressedCombination({CROUCH, JUMP}) returns true
     * only when both CROUCH and JUMP are pressed at the same time.
     */
    bool keysPressedCombination(const std::vector<KeyID> &keys);

    /**
     * @brief Updates input state and logs key press events to terminal
     *
     * Should be called once per frame to track state changes and log
     * when keys are pressed. Detects transitions from not-pressed to pressed.
     * If EventManager is set, will also emit input events.
     */
    void update();
    
    /**
     * @brief Set the EventManager for emitting input events
     * @param eventManager Pointer to EventManager (can be nullptr to disable events)
     */
    void setEventManager(EventManager* eventManager);

    /**
     * Get current window-relative mouse state from SDL_GetMouseState.
     */
    MouseState getMouseState() const;

    /**
     * Check if a specific mouse button is pressed (e.g., SDL_BUTTON_LEFT).
     */
    bool mouseButtonDown(Uint8 button) const;

  private:
    /**
     * @brief Get a human-readable name for a KeyID
     * @param key The KeyID to get the name for
     * @return String representation of the key name
     */
    const char *getKeyName(KeyID key) const;
};

#endif // GRAVITYGAME_INPUT_H