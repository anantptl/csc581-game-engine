#include "entity.h"
#include "structs.h"

Entity::Entity() {
    texture = nullptr;
    currentFrame = 0;
    framesInTexture = 1; // default to 1 frame

    position = new OrderedPair{0.0f, 0.0f};
    scaling = new OrderedPair{1.0f, 1.0f};

    velocity = new Velocity{{0.0f, 0.0f}, 0.0f};
    acceleration = new Acceleration{{0.0f, 0.0f}, 0.0f};

    physicsApplied = false;

    hitbox = SDL_FRect{position->x, position->y, 0.0f, 0.0f}; // width and height to be set when texture is assigned
}

Entity::~Entity() {
    delete position;
    delete scaling;
    delete velocity;
    delete acceleration;
    // Note: texture is not deleted here; manage texture memory separately
}