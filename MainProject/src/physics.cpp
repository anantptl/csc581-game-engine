#include "physics.h"
#include "entity.h"
#include <cmath>

int Physics::gravityWeight = 500;

/**
 * @brief Applies gravity to an entity over time
 * @param entity The entity to apply gravity to
 * @param dtSeconds Time elapsed in seconds
 *
 * Adds gravitational acceleration to the entity's velocity.
 * Only affects entities with physicsApplied set to true.
 */
void Physics::applyGravity(Entity &entity, float dtSeconds) {
    if (!entity.physicsApplied) {
        return;
    }
    const float accelerationY = static_cast<float>(gravityWeight);
    entity.velocity->direction.y += accelerationY * dtSeconds;

    /**
     * @brief Cap velocity magnitude to 500
     */
    float mag =
        std::sqrt(entity.velocity->direction.x * entity.velocity->direction.x +
                  entity.velocity->direction.y * entity.velocity->direction.y);
    if (mag > 500.0f) {
        entity.velocity->direction.x *= 500.0f / mag;
        entity.velocity->direction.y *= 500.0f / mag;
    }
}

// /**
//  * @brief Applies gravity with floor collision detection
//  * @param entity The entity to apply gravity to
//  * @param floorY The Y coordinate of the floor
//  * @param dtSeconds Time elapsed in seconds
//  *
//  * Applies gravity and prevents the entity from falling below the floor.
//  * Stops vertical velocity when the entity hits the floor.
//  */
// void Physics::applyGravityWithFloor(Entity &entity, float floorY, float
// dtSeconds) {
//     applyGravity(entity, dtSeconds);
//     if (entity.hitbox.y + entity.hitbox.h >= floorY) {
//         entity.hitbox.y = floorY - entity.hitbox.h;
//         if (entity.velocity) {
//             entity.velocity->direction.y = 0.0f;
//         }
//     }
// }

/**
 * @brief Checks if two axis-aligned bounding boxes are intersecting
 * @param a First bounding box
 * @param b Second bounding box
 * @return True if the boxes are intersecting, false otherwise
 */
bool Physics::isAABBIntersecting(const SDL_FRect &a, const SDL_FRect &b) {
    return SDL_HasRectIntersectionFloat(&a, &b);
}

/**
 * @brief Calculates collision manifold between two bounding boxes
 * @param a First bounding box
 * @param b Second bounding box
 * @return CollisionManifold containing collision information
 *
 * Returns detailed collision information including penetration depths
 * and separation normals for collision resolution.
 */
CollisionManifold Physics::getAABBManifold(const SDL_FRect &a,
                                           const SDL_FRect &b) {
    CollisionManifold m{false, 0.0f, 0.0f, 0, 0};

    SDL_FRect intersection;
    if (!SDL_GetRectIntersectionFloat(&a, &b, &intersection)) {
        return m;
    }

    m.colliding = true;
    m.overlapX = intersection.w;
    m.overlapY = intersection.h;

    const float axCenter = a.x + a.w * 0.5f;
    const float bxCenter = b.x + b.w * 0.5f;
    const float ayCenter = a.y + a.h * 0.5f;
    const float byCenter = b.y + b.h * 0.5f;

    const float dx = axCenter - bxCenter;
    const float dy = ayCenter - byCenter;

    if (intersection.w < intersection.h) {
        m.normalX = (dx < 0.0f) ? -1 : 1;
        m.normalY = 0;
    } else {
        m.normalX = 0;
        m.normalY = (dy < 0.0f) ? -1 : 1;
    }

    return m;
}
