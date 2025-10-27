// this file was created with minor AI Assistance

#include "entity.h"

#include <cmath>
#include <iostream>
#include <ostream>

#include "data_structs.h"
#include "physics.h"


Entity::Entity()
    : ownerClientId(-1)
    , localOnly(false)
    , isActive(true)
    , texture(nullptr)
    , textureID(-1)
    , currentFrame(0)
    , textureBox{0, 0, 0, 0}
    , scaling(std::make_unique<FloatPair>())
{
    currentFrame = 0;
    texture = nullptr;
    scaling->x = 1.0f;
    scaling->y = 1.0f;
    textureBox = {0.0f, 0.0f, 0.0f, 0.0f};
}

// Entity::Entity(const Entity& other)
// {
//     // NOTE: If you need strict thread-safety for copying, lock `other.mtx`
//     // externally before calling this ctor. You can't lock before an init-list.
//
//     // PODs and STL members: default memberwise copy in ctor body is fine/readable
//     ownerClientId   = other.ownerClientId;
//     localOnly       = other.localOnly;
//     isActive        = other.isActive;
//     shape           = other.shape;
//     texture         = other.texture;      // shallow by design
//     textureID       = other.textureID;
//     currentFrame    = other.currentFrame;
//     textureBox          = other.textureBox;
//     vertices        = other.vertices;     // vectors deep-copy themselves
//     verticesStable  = other.verticesStable;
//     radius          = other.radius;
//     width           = other.width;
//     height          = other.height;
//     ellipseRadii    = other.ellipseRadii;
//     mass            = other.mass;
//     inertia         = other.inertia;
//     rotation        = other.rotation;
//     inverseMass     = other.inverseMass;
//     inverseInertia  = other.inverseInertia;
//     angularVelocity = other.angularVelocity;
//     restitution     = other.restitution;
//     staticFriction  = other.staticFriction;
//     dynamicFriction = other.dynamicFriction;
//     physicsApplied  = other.physicsApplied;
//     gravityApplied  = other.gravityApplied;
//     grounded        = other.grounded;
//     textureBox          = other.textureBox;
//
//     // Owned heaps: explicit deep copies via helper
//     size               = clone_uptr(other.size);
//     position           = clone_uptr(other.position);
//     scaling            = clone_uptr(other.scaling);
//     velocity           = clone_uptr(other.velocity);
//     acceleration       = clone_uptr(other.acceleration);
//     angledAcceleration = clone_uptr(other.angledAcceleration);
//
//     // mtx is default-constructed here (fresh mutex per object)
// }
//
// Entity& Entity::operator=(const Entity& other)
// {
//     if (this == &other) return *this;
//
//     // Make deep copies of the unique_ptrs first (strong exception safety)
//     auto new_position           = clone_uptr(other.position);
//     auto new_scaling            = clone_uptr(other.scaling);
//     auto new_velocity           = clone_uptr(other.velocity);
//     auto new_acceleration       = clone_uptr(other.acceleration);
//     auto new_angledAcceleration = clone_uptr(other.angledAcceleration);
//     auto new_size                                = clone_uptr(other.size);
//
//     // Assign trivially-copied and STL-managed members
//     ownerClientId   = other.ownerClientId;
//     localOnly       = other.localOnly;
//     isActive        = other.isActive;
//     shape           = other.shape;
//     texture         = other.texture;      // shallow
//     textureID       = other.textureID;
//     currentFrame    = other.currentFrame;
//     textureBox          = other.textureBox;
//     vertices        = other.vertices;
//     verticesStable  = other.verticesStable;
//     radius          = other.radius;
//     width           = other.width;
//     height          = other.height;
//     ellipseRadii    = other.ellipseRadii;
//     mass            = other.mass;
//     inertia         = other.inertia;
//     rotation        = other.rotation;
//     inverseMass     = other.inverseMass;
//     inverseInertia  = other.inverseInertia;
//     angularVelocity = other.angularVelocity;
//     restitution     = other.restitution;
//     staticFriction  = other.staticFriction;
//     dynamicFriction = other.dynamicFriction;
//     physicsApplied  = other.physicsApplied;
//     gravityApplied  = other.gravityApplied;
//     grounded        = other.grounded;
//
//     // Commit new unique_ptrs (old ones auto-freed on overwrite)
//     size               = std::move(new_size);
//     position           = std::move(new_position);
//     scaling            = std::move(new_scaling);
//     velocity           = std::move(new_velocity);
//     acceleration       = std::move(new_acceleration);
//     angledAcceleration = std::move(new_angledAcceleration);
//
//     // mtx: keep this object's mutex; don't copy/move it
//     return *this;
// }
//
// // -------------------- MOVE --------------------
// Entity::Entity(Entity&& other) noexcept
// {
//     // Trivial/STL members: move or copy as appropriate
//     ownerClientId   = other.ownerClientId;
//     localOnly       = other.localOnly;
//     isActive        = other.isActive;
//     shape           = other.shape;
//     texture         = other.texture;      // shallow
//     textureID       = other.textureID;
//     currentFrame    = other.currentFrame;
//     textureBox          = other.textureBox;
//     vertices        = std::move(other.vertices);
//     verticesStable  = std::move(other.verticesStable);
//     radius          = other.radius;
//     width           = other.width;
//     height          = other.height;
//     ellipseRadii    = other.ellipseRadii;
//     mass            = other.mass;
//     inertia         = other.inertia;
//     rotation        = other.rotation;
//     inverseMass     = other.inverseMass;
//     inverseInertia  = other.inverseInertia;
//     angularVelocity = other.angularVelocity;
//     restitution     = other.restitution;
//     staticFriction  = other.staticFriction;
//     dynamicFriction = other.dynamicFriction;
//     physicsApplied  = other.physicsApplied;
//     gravityApplied  = other.gravityApplied;
//     grounded        = other.grounded;
//
//     // Owned heaps: steal pointers
//     size               = std::move(other.size);
//     position           = std::move(other.position);
//     scaling            = std::move(other.scaling);
//     velocity           = std::move(other.velocity);
//     acceleration       = std::move(other.acceleration);
//     angledAcceleration = std::move(other.angledAcceleration);
//
//     // mtx: this object gets a fresh mutex; 'other' keeps its own
// }
//
// Entity& Entity::operator=(Entity&& other) noexcept
// {
//     if (this == &other) return *this;
//
//     // Trivial/STL members
//     ownerClientId   = other.ownerClientId;
//     localOnly       = other.localOnly;
//     isActive        = other.isActive;
//     shape           = other.shape;
//     texture         = other.texture;      // shallow
//     textureID       = other.textureID;
//     currentFrame    = other.currentFrame;
//     textureBox          = other.textureBox;
//     vertices        = std::move(other.vertices);
//     verticesStable  = std::move(other.verticesStable);
//     radius          = other.radius;
//     width           = other.width;
//     height          = other.height;
//     ellipseRadii    = other.ellipseRadii;
//     mass            = other.mass;
//     inertia         = other.inertia;
//     rotation        = other.rotation;
//     inverseMass     = other.inverseMass;
//     inverseInertia  = other.inverseInertia;
//     angularVelocity = other.angularVelocity;
//     restitution     = other.restitution;
//     staticFriction  = other.staticFriction;
//     dynamicFriction = other.dynamicFriction;
//     physicsApplied  = other.physicsApplied;
//     gravityApplied  = other.gravityApplied;
//     grounded        = other.grounded;
//
//     // Owned heaps
//     size               = std::move(other.size);
//     position           = std::move(other.position);
//     scaling            = std::move(other.scaling);
//     velocity           = std::move(other.velocity);
//     acceleration       = std::move(other.acceleration);
//     angledAcceleration = std::move(other.angledAcceleration);
//
//     // mtx: keep this object's mutex separate
//     return *this;
// }

Entity::~Entity() {
    for (auto& [_, component] : components)
        component->onDestroy();
}


void Entity::initializeVariables() {

    auto pData = this->getComponent<PhysicsData>();
    auto gData = this->getComponent<GraphicsData>();
    auto eData = this->getComponent<EntityData>();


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
        pData->ellipseRadii = std::make_unique<FloatPair>(FloatPair{a, b});;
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
    auto *pData = this->getComponent<PhysicsData>();
    pData->physicsApplied = gravity;
}


void Entity::update(float dt) {
    for (auto& [_, component] : components)
        component->update(dt);
}

void Entity::initComponents() {
    for (auto& [_, component] : components)
        component->init();
}
