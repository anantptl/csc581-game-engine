#include "entity.h"

#include <cmath>
#include <iostream>
#include <ostream>
#include <oneapi/tbb/detail/_exception.h>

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

/**
 * @brief this is called after everything else is initialized for a given entity.
 * used to do final setup.
 */
void Entity::initializeVariables() {
    // initialize variables
    if (mass <= 0.0f) {
        inverseMass = 0.0f;
        inertia = std::numeric_limits<float>::infinity();
        inverseInertia = 0.0f;
        return;
    }

    // set inverse of mass
    inverseMass = 1.0f / mass;

    // based on shape type, calculate inertia of the objects
    switch (shape) {
        case SHAPE_POLYGON: {
            // Approximate inertia: treat polygon like a disk with bounding radius
            float maxRadiusSq = 0.0f;
            // if empty, add the four corners of the hitbox
            if (vertices.empty()) {
                SDL_FPoint topRight = {hitbox.w, 0};
                SDL_FPoint bottomRight = {hitbox.x, hitbox.h};
                SDL_FPoint bottomLeft = {0, hitbox.h};
                SDL_FPoint topLeft = {0, 0};

                vertices.push_back(topRight);
                vertices.push_back(bottomRight);
                vertices.push_back(bottomLeft);
                vertices.push_back(topLeft);
            }
            for (auto &v : vertices) {
                float d2 = v.x*v.x + v.y*v.y;
                if (d2 > maxRadiusSq) maxRadiusSq = d2;
            }
            inertia = 0.5f * mass * maxRadiusSq; // rough
            // (swap with polygon integral formula later if needed)
            break;
        }

        case SHAPE_CIRCLE: {
            inertia = 0.5f * mass * radius * radius;
            break;
        }

        case SHAPE_ELLIPSE: {
            const float a = width * 0.5f;
            const float b = height * 0.5f;
            inertia = 0.25f * mass * (a*a + b*b);
            ellipseRadii = {a, b};
            break;
        }

        case NULL_SHAPE: {
            std::cout << "Entity::initializeVariables: NULL_SHAPE Detected, something went horribly wrong."
                      << std::endl;
            break;
        }
        default: {
            std::cout << "Entity::initializeVariables: Shape type not recognized. something went horribly wrong"
                      << std::endl;
        }
    }

    inverseInertia = (inertia == 0.0f || !std::isfinite(inertia))
                 ? 0.0f
                 : 1.0f / inertia;
}
