// this file was created with minor AI Assistance

#include "entity.h"

#include <cmath>
#include <iostream>
#include <ostream>

#include "data_structs.h"
#include "physics.h"
#include "UUID.h"

Entity::Entity()
    : ownerClientId(-1),
      UUID(UUID::genUUID()),
      entityID({0,0})
{
}

Entity::Entity(int clientId, EntityID id)
    : ownerClientId(clientId),
      UUID(UUID::genUUID()),
      entityID(id)
{
}

Entity::Entity(int clientId, EntityID id, __uint128_t uuid)
    : ownerClientId(clientId),
      UUID(uuid),
      entityID(id)
{
}

void Entity::initializeVariables() {

    auto* pData = this->getComponent<PhysicsData>();
    auto* gData = this->getComponent<GraphicsData>();


    if (pData->mass <= 0.0f) {
        pData->inverseMass = 0.0f;
        pData->inertia = std::numeric_limits<float>::infinity();
        pData->inverseInertia = 0.0f;
        return;
    }

    pData->inverseMass = 1.0f / pData->mass;

    switch (pData->shape) {

    case SHAPE_CIRCLE: {
        pData->inertia = 0.5f * pData->mass * pData->radius * pData->radius;
        break;
    }

    case SHAPE_ELLIPSE: {
        const float a = pData->width * 0.5f;
        const float b = pData->height * 0.5f;
        pData->inertia = 0.25f * pData->mass * (a * a + b * b);
        pData->ellipseRadii = {a, b};
        break;
    }

    case NULL_SHAPE: {
        std::cout << "Entity::initializeVariables: NULL_SHAPE Detected, "
                     "something went horribly wrong."
                  << std::endl;
        break;
    }
    default: {
        float maxRadiusSq = 0.0f;
        if (pData->vertices.empty()) {

            SDL_FRect textureBox = gData->textureBox;

            SDL_FPoint topRight = {textureBox.w / 2, -textureBox.h / 2};
            SDL_FPoint bottomRight = {textureBox.w / 2, textureBox.h / 2};
            SDL_FPoint bottomLeft = {-textureBox.w / 2, textureBox.h / 2};
            SDL_FPoint topLeft = {-textureBox.w / 2, -textureBox.h / 2};

            pData->vertices.push_back(topRight);
            pData->vertices.push_back(topLeft);
            pData->vertices.push_back(bottomLeft);
            pData->vertices.push_back(bottomRight);
        }
        for (auto &v : pData->vertices) {
            float d2 = v.x * v.x + v.y * v.y;
            if (d2 > maxRadiusSq)
                maxRadiusSq = d2;
        }

        pData->verticesStable = pData->vertices;

        for (auto &v : pData->vertices) {
            v.x += pData->position.x;
            v.y += pData->position.y;
        }

        pData->shape = SHAPE_POLYGON;

        pData->inertia = 0.5f * pData->mass * maxRadiusSq;
        break;
    }
    }

    pData->inverseInertia =
        (pData->inertia == 0.0f || !std::isfinite(pData->inertia)) ? 0.0f : 1.0f / pData->inertia;
}

void Entity::setPhysicsApplied(bool physics) {
    auto *pData = this->getComponent<PhysicsData>();
    pData->physicsApplied = physics;
    if (pData->physicsApplied) {
        pData->mass = std::numeric_limits<float>::infinity();
        pData->inverseMass = 0;
        pData->inverseInertia = 0;
        pData->inertia = std::numeric_limits<float>::infinity();
    }
}

void Entity::setGravityApplied(bool gravity) {
    if (auto* phys = getComponent<PhysicsData>()) {
        phys->gravityApplied = gravity;
    }
}


void Entity::update(float dt) {
    // Iterate over fixed array of component pointers
    for (uint32_t i = 0; i < componentCount; i++) {
        Component* comp = components[i];
        if (comp) {
            comp->update(dt);
        }
    }
}

void Entity::initComponents() {
    // Iterate over fixed array of component pointers
    for (uint32_t i = 0; i < componentCount; i++) {
        Component* comp = components[i];
        if (comp) {
            comp->setOwner(this);
            comp->init();
        }
    }
}
