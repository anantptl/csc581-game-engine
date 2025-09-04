#pragma once
#include <SDL3/SDL.h>


//General purpose struct for ordered pairs for readability and simplicity
struct OrderedPair {
    float x;
    float y;
};

//Struct for simplicity
struct Velocity {
    OrderedPair direction;
    float magnitude;
};

struct Acceleration {
    OrderedPair direction;
    float magnitude;
};

// for entity collision calculation
struct BoundingBox {
    SDL_FRect box;
};

// for texture management
struct Texture {
    SDL_Texture* texture = nullptr;
    SDL_FRect srcRect;
    SDL_FRect dstRect;
};

// for collision management
struct CollisionManifold {
    bool colliding;
    float overlapX;
    float overlapY;
    int normalX;
    int normalY;
};