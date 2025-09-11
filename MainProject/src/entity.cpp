#include "entity.h"
#include "structs.h"

Entity::Entity() {
    texture = nullptr;
    currentFrame = 0;
    framesInTexture = 1;
    grounded = false;

    position = new OrderedPair{0.0f, 0.0f};
    scaling = new OrderedPair{1.0f, 1.0f};

    velocity = new Velocity{{0.0f, 0.0f}, 0.0f};
    acceleration = new Acceleration{{0.0f, 0.0f}, 0.0f};

    physicsApplied = false;

    hitbox = SDL_FRect{position->x, position->y, 0.0f, 0.0f};
}

Entity::~Entity() {
    delete position;
    delete scaling;
    delete velocity;
    delete acceleration;
}