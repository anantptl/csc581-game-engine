#include "engineComponents.h"

#include "entity.h"
#include "physics.h"
#include "Render.h"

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
    Physics::UpdateEntity(*owner_, deltaTime);
}

void PhysicsData::onDestroy() {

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

void GraphicsData::update(float deltaTime) {
    Render::UpdateEntity(owner_, deltaTime);
}

void GraphicsData::onDestroy() {

}
