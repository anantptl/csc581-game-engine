#pragma once
#include <SDL3/SDL.h>

/**
 * @brief General purpose struct for ordered pairs for readability and
 * simplicity
 */
struct OrderedPair {
    float x;
    float y;
};

/**
 * @brief Struct for simplicity
 */
struct Velocity {
    OrderedPair direction;
    float magnitude;
};

struct Acceleration {
    OrderedPair direction;
    float magnitude;
};

/**
 * @brief For texture management
 */
struct Texture {
    SDL_Texture *texture = nullptr;
    SDL_FRect srcRect;
    SDL_FRect dstRect;
};

struct CollisionManifold {
    bool colliding;
    float overlapX;
    float overlapY;
    int normalX;
    int normalY;
};