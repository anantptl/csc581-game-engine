#pragma once
#include "structs.h"

/**
 * @class Entity
 * @brief Represents a game entity with position, texture, physics, and animation capabilities
 * 
 * The Entity class serves as the fundamental building block for all game objects.
 * It manages position, scaling, velocity, acceleration, texture rendering, and animation.
 * Entities can have physics applied to them and support sprite sheet animations.
 */
class Entity {
    public:
    /**
     * @brief Default constructor that initializes entity with default values
     * 
     * Creates a new entity at origin (0,0) with default scaling (1,1),
     * no velocity or acceleration, and physics disabled.
     */
    Entity();
    
    /**
     * @brief Destructor that cleans up dynamically allocated memory
     * 
     * Frees memory allocated for position, scaling, velocity, and acceleration.
     * Note: Texture memory is managed separately by the EntityManager.
     */
    ~Entity();

    /** @brief Pointer to the texture used for rendering this entity */
    Texture* texture;
    
    /** @brief Current frame index for sprite sheet animation (0-based) */
    int currentFrame;
    
    /** @brief Total number of frames in the sprite sheet texture */
    int framesInTexture;

    /** @brief Collision detection rectangle used by SDL rendering and physics */
    SDL_FRect hitbox; 

    /** @brief Entity's world position coordinates (x, y) */
    OrderedPair *position;
    
    /** @brief Entity's scaling factors for width and height */
    OrderedPair *scaling;

    /** @brief Entity's velocity with direction and magnitude */
    Velocity *velocity;
    
    /** @brief Entity's acceleration with direction and magnitude */
    Acceleration *acceleration;

    /** @brief Flag indicating whether physics simulation is applied to this entity */
    bool physicsApplied;

    /** @brief Grounded state for platformer logic (false = air, true = grounded) */
    bool grounded; 

};