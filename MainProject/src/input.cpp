// this file was created with minor AI Assistance

#include "input.h"
#include <SDL3/SDL.h>

inputHandler::inputHandler() {}

inputHandler::~inputHandler() {}

bool inputHandler::keyPressed(KeyID key) {

    if (key == UP) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_W];
    } else if (key == DOWN) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_S];
    } else if (key == LEFT) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_A];
    } else if (key == RIGHT) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_D];
    } else if (key == SPAWN) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_SPACE];
    } else if (key == SCALE) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_Q];
    } else if (key == CONSTANT_SCALE) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_E];
    } else if (key == PAUSE_TOGGLE) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_P];
    } else if (key == SPEED_INC) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_UP];
    } else if (key == SPEED_DEC) {
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_DOWN];
    }
    return false;
}

bool inputHandler::keyReleased(KeyID key) { return !keyPressed(key); }

MouseState inputHandler::getMouseState() const {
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

bool inputHandler::mouseButtonDown(Uint8 button) const {
    SDL_PumpEvents();
    SDL_MouseButtonFlags buttons = SDL_GetMouseState(nullptr, nullptr);
    return (buttons & SDL_BUTTON_MASK(button)) != 0;
}
