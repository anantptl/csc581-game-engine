// this file was created with minor AI Assistance

#ifndef GRAVITYGAME_INPUT_H
#define GRAVITYGAME_INPUT_H

#endif // GRAVITYGAME_INPUT_H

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
