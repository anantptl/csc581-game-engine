//
// Created by eh396 on 11/16/25.
//

#include "PhysicsEvents.h"
#include "../EventSystem/Event.h"
#include "../EventSystem/EventTypes.h"
#include "../physics.h"
void PhysicsEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::APPLY_GRAVITY) {
        Entity* ent = event.getAs<Entity*>("Entity").value();
        float dt    = event.getAs<float>("DeltaTime").value();

        Physics::applyGravity(*ent, dt);
    }
    else if (event.type() == EventTypes::COLLISION) {
        Entity* a = event.getAs<Entity*>("EntityA").value();
        Entity* b = event.getAs<Entity*>("EntityB").value();
        bool colliding = event.getAs<bool>("Colliding").value();
        SDL_FPoint normal = event.getAs<SDL_FPoint>("Normal").value();
        float penetration = event.getAs<float>("Penetration").value();
        int contactCount = event.getAs<int>("ContactCount").value();
        SDL_FPoint contacts[2] = {event.getAs<SDL_FPoint>("ContactA").value(), event.getAs<SDL_FPoint>("ContactB").value()};
        CollisionInfo M;
        M.colliding = colliding;
        M.penetration = penetration;
        M.normal = normal;
        M.contactCount = contactCount;
        for (int i = 0; i < contactCount; ++i) {
            M.contacts[i] = contacts[i];
        }
        Physics::resolveCollision(*a, *b, M);
        Physics::positionalCorrection(*a, *b, M);
    }
}
