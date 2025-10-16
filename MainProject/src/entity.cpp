// this file was created with minor AI Assistance

#include "entity.h"

#include <cmath>
#include <iostream>
#include <ostream>

#include "data_structs.h"

Entity::Entity() {
    texture = nullptr;
    currentFrame = 0;
    grounded = false;

    position = new FloatPair{0.0f, 0.0f};
    scaling = new FloatPair{1.0f, 1.0f};

    velocity = new Velocity{{0.0f, 0.0f}, 0.0f};
    acceleration = new Acceleration{{0.0f, 0.0f}, 0.0f};

    physicsApplied = false;

    hitbox = SDL_FRect{position->x, position->y, 0.0f, 0.0f};
}

Entity::~Entity() {
    delete position;
    delete scaling;
    delete velocity;
    delete acceleration;
}

void Entity::initializeVariables() {
    if (mass <= 0.0f) {
        inverseMass = 0.0f;
        inertia = std::numeric_limits<float>::infinity();
        inverseInertia = 0.0f;
        return;
    }

    inverseMass = 1.0f / mass;

    switch (shape) {

    case SHAPE_CIRCLE: {
        inertia = 0.5f * mass * radius * radius;
        break;
    }

    case SHAPE_ELLIPSE: {
        const float a = width * 0.5f;
        const float b = height * 0.5f;
        inertia = 0.25f * mass * (a * a + b * b);
        ellipseRadii = {a, b};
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
        if (vertices.empty()) {
            SDL_FPoint topRight = {hitbox.w / 2, -hitbox.h / 2};
            SDL_FPoint bottomRight = {hitbox.w / 2, hitbox.h / 2};
            SDL_FPoint bottomLeft = {-hitbox.w / 2, hitbox.h / 2};
            SDL_FPoint topLeft = {-hitbox.w / 2, -hitbox.h / 2};

            vertices.push_back(topRight);
            vertices.push_back(topLeft);
            vertices.push_back(bottomLeft);
            vertices.push_back(bottomRight);
        }
        for (auto &v : vertices) {
            float d2 = v.x * v.x + v.y * v.y;
            if (d2 > maxRadiusSq)
                maxRadiusSq = d2;
        }

        verticesStable = vertices;

        shape = SHAPE_POLYGON;

        inertia = 0.5f * mass * maxRadiusSq;
        break;
    }
    }

    inverseInertia =
        (inertia == 0.0f || !std::isfinite(inertia)) ? 0.0f : 1.0f / inertia;
}

void Entity::setPhysicsApplied(bool physics) {
    physicsApplied = physics;
    if (physicsApplied) {
        this->mass = std::numeric_limits<float>::infinity();
        this->inverseMass = 0;
        this->inverseInertia = 0;
        this->inertia = std::numeric_limits<float>::infinity();
    }
}

void Entity::setGravityApplied(bool gravity) {}
