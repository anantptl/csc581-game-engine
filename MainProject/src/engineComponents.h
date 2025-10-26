#pragma once
#include <memory>
#include <mutex>
#include <vector>

#include "Component.h"
#include "data_structs.h"

// all components must abide by Component class structure

struct PhysicsData: public Component {
    // mass stuff
    float mass = 1.0f;
    float inverseMass = 0.0f;
    float inertia = 0.0f;
    float inverseInertia = 0.0f;
    float rotation = 0.0f;

    // movement calculation variables
    std::unique_ptr<FloatPair>    size;
    std::unique_ptr<FloatPair>    position;
    std::unique_ptr<FloatPair>    scaling;
    std::unique_ptr<Velocity>     velocity;
    std::unique_ptr<Acceleration> acceleration;
    std::unique_ptr<Acceleration> angledAcceleration;


    // friction logic
    float angularVelocity = 0.0f; // radians/sec
    float restitution = 0.1f;     // 0..1 (bounciness)
    float staticFriction = 0.6f;  // μ_s
    float dynamicFriction = 0.4f; // μ_k

    ShapeType shape;

    //for now, keep all shape stuff here
    // circle
    float radius = 0.0f;

    //ellipse
    float width = 0.0f;
    float height = 0.0f;
    std::unique_ptr<FloatPair> ellipseRadii;

    //polygons
    std::vector<SDL_FPoint> vertices;
    std::vector<SDL_FPoint> verticesStable;

    // flags
    bool physicsApplied = false;
    bool gravityApplied = false;

    void init() override;
    void update(float dt) override;
    void onDestroy() override;
    std::string getName() const override{return "Physics";};
};

struct EntityData: public Component {
    int ownerClientId = -1;
    bool localOnly = false;
    bool isActive = true;
    mutable std::mutex mtx;

    void init() override;
    void update(float dt) override;
    void onDestroy() override;
    std::string getName() const override{return "Entity";};
};

struct GraphicsData: public Component {
    Texture *texture = nullptr;
    int textureId = -1;
    int currentFrame = 0;
    SDL_FRect textureBox = {0, 0, 0, 0};

    void init() override;
    void update(float dt) override;
    void onDestroy() override;
    std::string getName() const override{return "Graphics";};
};

