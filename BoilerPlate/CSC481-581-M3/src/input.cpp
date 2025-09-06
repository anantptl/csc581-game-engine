#ifndef GRAVITYGAME_INPUT_H
#define GRAVITYGAME_INPUT_H

#endif //GRAVITYGAME_INPUT_H

#include <SDL3/SDL.h>
#include "input.h"

/**
 * @brief Default constructor
 */
inputHandler::inputHandler() {
    
}

/**
 * @brief Destructor
 */
inputHandler::~inputHandler() {

}

/**
 * @brief Checks if a specific abstract key is currently pressed
 * @param key The abstract key ID to check
 * @return True if the key is pressed, false otherwise
 * 
 * Maps the abstract key ID to the corresponding SDL scan code
 * and returns the current state from SDL_GetKeyboardState.
 */
bool inputHandler::keyPressed(KeyID key) {

    if (key == UP) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_W];
    }
    else if (key == DOWN) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_S];
    }
    else if (key == LEFT) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_A];
    }
    else if (key == RIGHT) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_D];
    }
    else if (key == SPAWN) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_SPACE];
    }
    else if (key == SCALE) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_Q];
    }
    else if (key == CONSTANT_SCALE) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_E];
    }
    return false;
}

/**
 * @brief Checks if a specific abstract key is currently released
 * @param key The abstract key ID to check
 * @return True if the key is released, false otherwise
 * 
 * Returns the opposite of keyPressed() for the given key.
 */
bool inputHandler::keyReleased(KeyID key) {
    return !keyPressed(key);
}
