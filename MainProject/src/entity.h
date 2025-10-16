// this file was created with minor AI Assistance

#pragma once
#include <memory>
#include <vector>
#include "data_structs.h"
#include <mutex>
#include <utility>

/**
 * @class Entity
 * @brief Represents a game entity with position, texture, physics, and
 * animation capabilities
 *
 * The Entity class serves as the fundamental building block for all game
 * objects. It manages position, scaling, velocity, acceleration, texture
 * rendering, and animation. Entities can have physics applied to them and
 * support sprite sheet animations.
 */
class Entity {

  public:
    /**
     * @brief Default constructor that initializes entity with default values
     *
     * Creates a new entity at origin (0,0) with default scaling (1,1),
     * no velocity or acceleration, and physics disabled.
     */
    Entity();

    /**
     * @brief Destructor that cleans up dynamically allocated memory
     *
     * Frees memory allocated for position, scaling, velocity, and acceleration.
     * Note: Texture memory is managed separately by the EntityManager.
     */
    ~Entity() = default;

    // Deep copy
    Entity(const Entity& other);
    Entity& operator=(const Entity& other);

    // Move
    Entity(Entity&& other) noexcept;
    Entity& operator=(Entity&& other) noexcept;

    int ownerClientId = -1;
    mutable std::mutex mtx;

    bool localOnly = false;
    bool isActive = true;

    /** enum used to define what shape behaviors will be used to calculate
     * collision
     *
     */
    ShapeType shape;

    /** @brief Pointer to the texture used for rendering this entity */
    Texture *texture;

    /** @brief stores index of texture in the texture list - this should be
     * syncronized between server and all clients */
    int textureID;

    /** @brief Current frame index for sprite sheet animation (0-based) */
    int currentFrame;

    /** @brief Collision detection rectangle used by SDL rendering and physics
     */
    SDL_FRect hitbox;

    /** @brief POLYGON: List of points used for collision detection. Points are
     * organized in clockwise order By default, four points will be generated in
     * clockwise order starting from the top right corner of an assumed
     * rectangle hitbox. It is recommended to start ordering points from the
     * right of the top most point
     */
    std::vector<SDL_FPoint> vertices;
    // this holds the origional locations of the verticies, do not modify this
    // one after instantiation or the update code will not accurately move
    // objects.
    std::vector<SDL_FPoint> verticesStable;

    /**
     * @brief CIRCLE: stores the radius of the circle, used for collision
     * detection and physics calculations
     */
    float radius;

    /**
     * @brief ELLIPSE: Stores the height and width of the ellipse facing up.
     */
    float width;
    float height;
    FloatPair ellipseRadii;

    /** @brief the object's mass */
    float mass = 1;

    /**@brief moment of inertia */
    float inertia;

    /**@brief the object's rotation */
    float rotation = 1;

    // helpers for math calculations
    float inverseMass;
    float inverseInertia;

    // friction logic
    float angularVelocity = 0.0f; // radians/sec
    float restitution = 0.1f;     // 0..1 (bounciness)
    float staticFriction = 0.6f;  // μ_s
    float dynamicFriction = 0.4f; // μ_k


    std::unique_ptr<FloatPair>    size;
    std::unique_ptr<FloatPair>    position;
    std::unique_ptr<FloatPair>    scaling;
    std::unique_ptr<Velocity>     velocity;
    std::unique_ptr<Acceleration> acceleration;
    std::unique_ptr<Acceleration> angledAcceleration;


    /** @brief Flag indicating whether physics simulation is applied to this
     * entity */
    bool physicsApplied;

    /** @brief Flag indicating whether gravity is applied to this entity with
     * gravity related flag */
    // physics must be applied for this flag to be considered.
    bool gravityApplied;

    /** @brief Grounded state for platformer logic (false = air, true =
     * grounded) */
    bool grounded;

    /** @brief this is called after all variables, textures, and assets for this
     * entity is loaded in */
    void initializeVariables();

    void setPhysicsApplied(bool physics);

    void setGravityApplied(bool gravity);

  private:
    template<typename T>
    static std::unique_ptr<T> clone_uptr(const std::unique_ptr<T>& p) {
        return p ? std::make_unique<T>(*p) : nullptr;
    }
};