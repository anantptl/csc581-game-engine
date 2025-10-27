#include "engineComponents.h"

#include "entity.h"


void PhysicsData::init() {
    size = std::make_unique<FloatPair>(FloatPair{0.0f, 0.0f});
    position = std::make_unique<FloatPair>(FloatPair{0.0f, 0.0f});
    velocity = std::make_unique<Velocity>(Velocity{{0.0f, 0.0f}, 0.0f});
    acceleration = std::make_unique<Acceleration>(Acceleration{{0.0f, 0.0f}, 0.0f});
    angledAcceleration = std::make_unique<Acceleration>(Acceleration{{0.0f, 0.0f}, 0.0f});
    ellipseRadii = std::make_unique<FloatPair>(FloatPair{0.0f, 0.0f});
    physicsApplied = false;
    verticesStable = vertices;
}

void PhysicsData::update(float deltaTime) {
    if ((velocity || acceleration) &&
        physicsApplied) {
        velocity->direction.x +=
            acceleration->direction.x * deltaTime;
        velocity->direction.y +=
            acceleration->direction.y * deltaTime;
        // Clear per-frame acceleration to avoid unbounded accumulation
        acceleration->direction = {0.0f, 0.0f};
        position->x += velocity->direction.x * deltaTime;
        position->y += velocity->direction.y * deltaTime;
        } else if (velocity) {
            position->x += velocity->direction.x *
                                   velocity->magnitude * deltaTime;
            position->y += velocity->direction.y *
                                   velocity->magnitude * deltaTime;
        }

    for (int i = 0; i < vertices.size(); i++) {
        vertices[i].x =
            verticesStable[i].x + position->x;
        vertices[i].y =
            verticesStable[i].y + position->y;
    }
}

void PhysicsData::onDestroy() {

}

void EntityData::init() {
    ownerClientId = -1;
    localOnly = false;
    isActive = true;
}

void EntityData::update(float dt) {

}

void EntityData::onDestroy() {

}

void GraphicsData::init() {
    texture = nullptr;
    textureBox = {0.0f, 0.0f, 0.0f, 0.0f};
    textureID = -1;
    currentFrame = 0;
    scaling = std::make_unique<FloatPair>(FloatPair{1.0f, 1.0f});
    frameCounter = 0;
    animation_delay = 50;
}

void GraphicsData::update(float dt) {
    frameCounter++;
    textureBox.x = owner_->getComponent<PhysicsData>()->position->x;
    textureBox.y = owner_->getComponent<PhysicsData>()->position->y;

    if (owner_->getComponent<EntityData>()->ownerClientId > -1) {
        if (texture && texture->framesInTexture > 1) {
            if (frameCounter % animation_delay == 0) {
                currentFrame = (currentFrame + 1) % texture->framesInTexture;
            }
        }
    }
}

void GraphicsData::onDestroy() {

}
