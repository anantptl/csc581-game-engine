// this file was created with minor AI Assistance

#include "InputSystem.h"
#include "EventSystem/Event.h"
#include "EventSystem/EventTypes.h"
#include "EventSystem/event_manager.h"
#include <SDL3/SDL.h>
#include <iostream>
#include <vector>

InputSystem::InputSystem() { initializeCombinations(); }

void InputSystem::initializeCombinations() {
    // Define combinations and their component keys
    // ULTRA_BOOST is composed of BOOST, UP, and SPAWN
    combinationComponents_[ULTRA_BOOST] = {BOOST, UP, SPACE};

    // BOOST is composed of UP
    combinationComponents_[BOOST] = {UP};

    // Add more combinations here as needed
    // Example: combinationComponents_[NEW_COMBO] = {KEY1, KEY2, KEY3};

    // Space Invaders combination components
    combinationComponents_[LEFT_SKIP]  = {SPACE, LEFT};
    combinationComponents_[RIGHT_SKIP] = {SPACE, RIGHT};
}

bool InputSystem::checkCombinationActive(KeyID combinationKey,
                                          const bool *keyboardState) const {
    // Check combination based on raw keyboard state
    switch (combinationKey) {
    case BOOST:
        return keyboardState[SDL_SCANCODE_LSHIFT] &&
               keyboardState[SDL_SCANCODE_W];
    case ULTRA_BOOST:
        return keyboardState[SDL_SCANCODE_LSHIFT] &&
               keyboardState[SDL_SCANCODE_W] &&
               keyboardState[SDL_SCANCODE_SPACE];
    case LEFT_SKIP:
        return keyboardState[SDL_SCANCODE_SPACE] &&
               keyboardState[SDL_SCANCODE_A];
    case RIGHT_SKIP:
        return keyboardState[SDL_SCANCODE_SPACE] &&
               keyboardState[SDL_SCANCODE_D];
    default:
        return false;
    }
}

KeyID InputSystem::findMostSpecificActiveCombination(
    const bool *keyboardState) const {
    KeyID mostSpecific = static_cast<KeyID>(-1); // Invalid key
    int maxComponents = 0;

    // Check all combinations, find the one with the most components that's
    // active
    for (const auto &pair : combinationComponents_) {
        KeyID comboKey = pair.first;
        int componentCount = static_cast<int>(pair.second.size());

        // Only consider if it has more components than current best and is
        // active
        if (componentCount > maxComponents &&
            checkCombinationActive(comboKey, keyboardState)) {
            mostSpecific = comboKey;
            maxComponents = componentCount;
        }
    }

    return mostSpecific;
}

InputSystem::~InputSystem() {}

bool InputSystem::keyPressed(KeyID key) {
    SDL_PumpEvents();
    const bool *keyboardState = SDL_GetKeyboardState(NULL);

    // Find the most specific active combination
    KeyID activeCombo = findMostSpecificActiveCombination(keyboardState);

    // If a combination is active, handle it generically
    if (activeCombo != static_cast<KeyID>(-1)) {
        // If checking for the active combination itself, return true
        if (key == activeCombo) {
            return true;
        }

        // If checking for a component of the active combination, suppress it
        auto it = combinationComponents_.find(activeCombo);
        if (it != combinationComponents_.end()) {
            for (KeyID component : it->second) {
                if (key == component) {
                    return false; // Suppress component key
                }
            }
        }
    }

    // Check if this key is a combination (needs special handling)
    if (combinationComponents_.find(key) != combinationComponents_.end()) {
        return checkCombinationActive(key, keyboardState);
    }

    // Normal key checks (only reached if not suppressed by combinations)
    if (key == UP) {
        return keyboardState[SDL_SCANCODE_W];
    } else if (key == DOWN) {
        return keyboardState[SDL_SCANCODE_S];
    } else if (key == LEFT) {
        return keyboardState[SDL_SCANCODE_A];
    } else if (key == RIGHT) {
        return keyboardState[SDL_SCANCODE_D];
    } else if (key == SPACE) {
        return keyboardState[SDL_SCANCODE_SPACE];
    } else if (key == SCALE) {
        return keyboardState[SDL_SCANCODE_Q];
    } else if (key == CONSTANT_SCALE) {
        return keyboardState[SDL_SCANCODE_E];
    } else if (key == PAUSE_TOGGLE) {
        return keyboardState[SDL_SCANCODE_P];
    } else if (key == SPEED_INC) {
        return keyboardState[SDL_SCANCODE_UP];
    } else if (key == SPEED_DEC) {
        return keyboardState[SDL_SCANCODE_DOWN];
    }

    // Replay key bindings
    else if (key == START_RECORDING) {
        return keyboardState[SDL_SCANCODE_R];
    } else if (key == STOP_RECORDING) {
        return keyboardState[SDL_SCANCODE_T];
    } else if (key == PLAY_REPLAY) {
        return keyboardState[SDL_SCANCODE_I];
    } else if (key == QUIT_REPLAY) {
        return keyboardState[SDL_SCANCODE_O];
    } else if (key == REWIND_REPLAY) {
        return keyboardState[SDL_SCANCODE_Y];
    } else if (key == FAST_FORWARD_REPLAY) {
        return keyboardState[SDL_SCANCODE_U];
    }

    // Other Key Bindings
    else if   (key == SHRINK_MODE) {
        return keyboardState[SDL_SCANCODE_K];
    } else if (key == GROW_MODE) {
        return keyboardState[SDL_SCANCODE_L];
    }
    return false;
}

bool InputSystem::keyReleased(KeyID key) { return !keyPressed(key); }

MouseState InputSystem::getMouseState() const {
    float x = 0.0f;
    float y = 0.0f;
    // Ensure SDL's input state is up to date if the main loop hasn't pumped
    // yet.
    SDL_PumpEvents();
    SDL_MouseButtonFlags buttons = SDL_GetMouseState(&x, &y);
    MouseState state;
    state.x = x;
    state.y = y;
    state.buttons = buttons;
    return state;
}

bool InputSystem::mouseButtonDown(Uint8 button) const {
    SDL_PumpEvents();
    SDL_MouseButtonFlags buttons = SDL_GetMouseState(nullptr, nullptr);
    return (buttons & SDL_BUTTON_MASK(button)) != 0;
}

bool InputSystem::keysPressedCombination(const std::vector<KeyID> &keys) {
    if (keys.empty()) {
        return false;
    }

    // Check if all keys in the combination are pressed
    for (KeyID key : keys) {
        if (!keyPressed(key)) {
            return false;
        }
    }
    return true;
}

void InputSystem::setEventManager(EventManager *eventManager) {
    eventManager_ = eventManager;
}

void InputSystem::update() {
    if (!eventManager_) {
        // If no event manager, just update state tracking
        SDL_PumpEvents();
        for (int key = UP; key <= FAST_FORWARD_REPLAY; ++key) {
            previousKeyStates_[key] = keyPressed(static_cast<KeyID>(key));
        }
        MouseState mouse = getMouseState();
        previousMouseButtons_ = mouse.buttons;
        previousMouseX_ = mouse.x;
        previousMouseY_ = mouse.y;
        return;
    }

    SDL_PumpEvents();
    const bool *keyboardState = SDL_GetKeyboardState(nullptr);

    // Detect key state changes
    bool newlyPressed[KEY_COUNT]{false};
    bool newlyReleased[KEY_COUNT]{false};
    for (int key = UP; key <= FAST_FORWARD_REPLAY; ++key) {
        KeyID keyID = static_cast<KeyID>(key);
        bool currentlyPressed = keyPressed(keyID);
        bool previouslyPressed = previousKeyStates_[key];

        newlyPressed[key] = currentlyPressed && !previouslyPressed;
        newlyReleased[key] = !currentlyPressed && previouslyPressed;
        previousKeyStates_[key] = currentlyPressed;
    }

    // Suppress component keys when combinations are active
    bool suppressed[KEY_COUNT]{false};
    KeyID activeCombo = findMostSpecificActiveCombination(keyboardState);
    if (activeCombo != static_cast<KeyID>(-1) && newlyPressed[activeCombo]) {
        auto it = combinationComponents_.find(activeCombo);
        if (it != combinationComponents_.end()) {
            for (KeyID component : it->second) {
                suppressed[component] = true;
            }
        }
    }

    // Emit key events for non-suppressed state changes
    for (int key = UP; key <= FAST_FORWARD_REPLAY; ++key) {
        if (suppressed[key])
            continue;

        KeyID keyID = static_cast<KeyID>(key);
        if (newlyPressed[key]) {
            std::cout << "[Input] Key pressed: " << getKeyName(keyID)
                      << std::endl;
            Event event(EventTypes::KEY_PRESSED);
            event.setInt("KeyID", static_cast<int>(keyID));

            eventManager_->queue(event);
        } else if (newlyReleased[key]) {
            Event event(EventTypes::KEY_RELEASED);
            event.setInt("KeyID", static_cast<int>(keyID));
            eventManager_->queue(event);
        }
    }

    // Process mouse events
    MouseState mouse = getMouseState();

    // Emit mouse movement event
    if (mouse.x != previousMouseX_ || mouse.y != previousMouseY_) {
        Event event(EventTypes::MOUSE_MOVE);
        event.setFloat("X", mouse.x);
        event.setFloat("Y", mouse.y);
        eventManager_->queue(event);
    }

    // Emit mouse button events using elegant loop
    static constexpr struct {
        Uint8 button;
        SDL_MouseButtonFlags mask;
        const char *name;
    } buttons[] = {
        {SDL_BUTTON_LEFT, SDL_BUTTON_MASK(SDL_BUTTON_LEFT), "LEFT"},
        {SDL_BUTTON_RIGHT, SDL_BUTTON_MASK(SDL_BUTTON_RIGHT), "RIGHT"},
        {SDL_BUTTON_MIDDLE, SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE), "MIDDLE"}};

    for (const auto &btn : buttons) {
        bool currentlyPressed = (mouse.buttons & btn.mask) != 0;
        bool previouslyPressed = (previousMouseButtons_ & btn.mask) != 0;

        if (currentlyPressed && !previouslyPressed) {
            std::cout << "[Input] Mouse button pressed: " << btn.name << " at ("
                      << mouse.x << ", " << mouse.y << ")" << std::endl;

            Event event(EventTypes::MOUSE_BUTTON_PRESSED);
            event.setInt("Button", btn.button);
            event.setFloat("X", mouse.x);
            event.setFloat("Y", mouse.y);
            eventManager_->queue(event);
        } else if (!currentlyPressed && previouslyPressed) {
            Event event(EventTypes::MOUSE_BUTTON_RELEASED);
            event.setInt("Button", btn.button);
            event.setFloat("X", mouse.x);
            event.setFloat("Y", mouse.y);
            eventManager_->queue(event);
        }
    }

    // Update previous mouse state
    previousMouseButtons_ = mouse.buttons;
    previousMouseX_ = mouse.x;
    previousMouseY_ = mouse.y;
}

const char *InputSystem::getKeyName(KeyID key) const {
    switch (key) {
    case UP:
        return "UP";
    case DOWN:
        return "DOWN";
    case LEFT:
        return "LEFT";
    case RIGHT:
        return "RIGHT";
    case BOOST:
        return "BOOST";
    case ULTRA_BOOST:
        return "ULTRA_BOOST";
    case SPACE:
        return "SPAWN";
    case SCALE:
        return "SCALE";
    case CONSTANT_SCALE:
        return "CONSTANT_SCALE";
    case PAUSE_TOGGLE:
        return "PAUSE_TOGGLE";
    case SPEED_INC:
        return "SPEED_INC";
    case SPEED_DEC:
        return "SPEED_DEC";
    case START_RECORDING:
        return "START_RECORDING";
    case STOP_RECORDING:
        return "STOP_RECORDING";
    case PLAY_REPLAY:
        return "PLAY_REPLAY";
    case QUIT_REPLAY:
        return "QUIT_REPLAY";
    case REWIND_REPLAY:
        return "REWIND_REPLAY";
    case FAST_FORWARD_REPLAY:
        return "FAST_FORWARD_REPLAY";
    case SHRINK_MODE:
        return "SHRINK_MODE";
    case GROW_MODE:
        return "GROW_MODE";
    case ATTACK:
        return "GROW_MODE";
    default:
        return "UNKNOWN";
    }
}
