#include "entity.h"
#include "structs.h"

/**
 * @brief Default constructor that initializes entity with default values
 * 
 * Creates a new entity at origin (0,0) with default scaling (1,1),
 * no velocity or acceleration, and physics disabled.
 */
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

/**
 * @brief Destructor that cleans up dynamically allocated memory
 * 
 * Frees memory allocated for position, scaling, velocity, and acceleration.
 * Note: Texture memory is managed separately by the EntityManager.
 */
Entity::~Entity() {
    delete position;
    delete scaling;
    delete velocity;
    delete acceleration;
}