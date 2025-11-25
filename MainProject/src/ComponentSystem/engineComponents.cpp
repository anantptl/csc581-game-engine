#include "engineComponents.h"

#include "../entity.h"
#include "../physics.h"
#include "../Render.h"

void PhysicsData::init() {
    size = {0.0f, 0.0f};
    position = {0.0f, 0.0f};
    velocity = {{0.0f, 0.0f}, 0.0f};
    acceleration = {{0.0f, 0.0f}, 0.0f};
    angledAcceleration = {{0.0f, 0.0f}, 0.0f};
    ellipseRadii = {0.0f, 0.0f};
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
    scaling = {1.0f, 1.0f};
    frameCounter = 0;
    animation_delay = 50;
}

void GraphicsData::update(float deltaTime) {
    Render::UpdateEntity(owner_, deltaTime);
}

void GraphicsData::onDestroy() {

}
