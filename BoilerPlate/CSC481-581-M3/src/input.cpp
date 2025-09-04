#ifndef GRAVITYGAME_INPUT_H
#define GRAVITYGAME_INPUT_H

#endif //GRAVITYGAME_INPUT_H

#include <iostream>
#include <SDL3/SDL.h>
#include "input.h"

// using namespace std;

inputHandler::inputHandler() {
    
}

inputHandler::~inputHandler() {

}

//Use these functions, or similar functions, to provide abstract remappable keyboard input
//Create Key IDs, which allow you to call keyPressed using an abstract game concept (e.g. left) instead of the key itself in the game
//In this input handler, you'll need to convert the abstract game concept to the physical key you poll from SDL_GetKeyboardState
//Returns the boolean received from SDL_GetKeyboardState
bool inputHandler::keyPressed(KeyID key) {

    if (key == UP) { // UP
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_W];
    }
    else if (key == DOWN) { // DOWN
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_S];
    }
    else if (key == LEFT) { // LEFT
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_A];
    }
    else if (key == RIGHT) { // RIGHT
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_D];
    }
    else if (key == SPAWN) { // SPAWN ENTITY
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_SPACE];
    }
    else if (key == SCALE) { // SCALING
        return SDL_GetKeyboardState(NULL)[SDL_SCANCODE_Q];
    }
    return false; // Default case if key is not mapped
}

// Implement keyReleased if needed
// Idea is to return the opposite of keyPressed
bool inputHandler::keyReleased(KeyID key) {
    return !keyPressed(key);
}
