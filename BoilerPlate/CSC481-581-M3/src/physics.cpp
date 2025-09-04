#include "physics.h"
#include "entity.h"

int Physics::gravityWeight = 1;

void Physics::applyGravity(Entity &entity, float dtSeconds) {
    if (!entity.physicsApplied || !entity.velocity) {
        return;
    }
    const float accelerationY = static_cast<float>(gravityWeight);
    entity.velocity->direction.y += accelerationY * dtSeconds;
}

void Physics::applyGravityWithFloor(Entity &entity, float floorY, float dtSeconds) {
    applyGravity(entity, dtSeconds);
    if (entity.hitbox.y + entity.hitbox.h >= floorY) {
        entity.hitbox.y = floorY - entity.hitbox.h;
        if (entity.velocity) {
            entity.velocity->direction.y = 0.0f;
        }
    }
}

bool Physics::isAABBIntersecting(const BoundingBox &a, const BoundingBox &b) {
    return SDL_HasRectIntersectionFloat(&a.box, &b.box);
}

CollisionManifold Physics::getAABBManifold(const BoundingBox &a, const BoundingBox &b) {
    CollisionManifold m{false, 0.0f, 0.0f, 0, 0};

    SDL_FRect intersection;
    if (!SDL_GetRectIntersectionFloat(&a.box, &b.box, &intersection)) {
        return m;
    }

    m.colliding = true;
    m.overlapX = intersection.w;
    m.overlapY = intersection.h;

    const float axCenter = a.box.x + a.box.w * 0.5f;
    const float bxCenter = b.box.x + b.box.w * 0.5f;
    const float ayCenter = a.box.y + a.box.h * 0.5f;
    const float byCenter = b.box.y + b.box.h * 0.5f;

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


