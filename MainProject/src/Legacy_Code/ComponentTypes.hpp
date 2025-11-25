#pragma once
#include "../data_structs.h"
#include "../entity_id.h"
#include <SDL3/SDL.h>
#include <functional>
#include <string>
#include <variant>
#include <vector>

// Forward declarations
struct Entity;

/**
 * @file ComponentTypes.hpp
 * @brief Component type definitions for the component-based system
 *
 * This file defines all supported component types using std::variant for
 * type safety and performance. Components are data containers that can be
 * attached to entities to give them specific behaviors and properties.
 */

// Forward declarations for component structs
struct PhysicsComponent;
struct NetworkComponent;
struct RenderComponent;
struct TransformComponent;

// Base component type that can hold different data types
using ComponentValue =
    std::variant<int, float, bool, SDL_FRect, SDL_Color, FloatPair, Velocity,
                 Acceleration, ShapeType, std::string, std::vector<SDL_FPoint>,
                 std::function<void(Entity &, float)>, // Update function
                 std::function<void(Entity &, SDL_Renderer *)>, // Render
                                                                // function
                 EntityID, PhysicsComponent, NetworkComponent, RenderComponent,
                 TransformComponent>;

/**
 * @brief Component type identifiers
 * These are used as keys in component maps
 */
namespace ComponentType {
// Core components
constexpr const char *POSITION = "position";
constexpr const char *VELOCITY = "velocity";
constexpr const char *ACCELERATION = "acceleration";
constexpr const char *SIZE = "size";
constexpr const char *SCALING = "scaling";
constexpr const char *ROTATION = "rotation";
constexpr const char *ACTIVE = "active";

// Physics components
constexpr const char *PHYSICS = "physics";
constexpr const char *MASS = "mass";
constexpr const char *INERTIA = "inertia";
constexpr const char *RESTITUTION = "restitution";
constexpr const char *STATIC_FRICTION = "static_friction";
constexpr const char *DYNAMIC_FRICTION = "dynamic_friction";
constexpr const char *GRAVITY_APPLIED = "gravity_applied";
constexpr const char *GROUNDED = "grounded";
constexpr const char *SHAPE = "shape";
constexpr const char *HITBOX = "hitbox";
constexpr const char *RADIUS = "radius";
constexpr const char *VERTICES = "vertices";

// Rendering components
constexpr const char *TEXTURE = "texture";
constexpr const char *TEXTURE_ID = "texture_id";
constexpr const char *COLOR = "color";
constexpr const char *CURRENT_FRAME = "current_frame";
constexpr const char *VISIBLE = "visible";

// Networking components
constexpr const char *NETWORKED = "networked";
constexpr const char *OWNER_CLIENT_ID = "owner_client_id";
constexpr const char *LOCAL_ONLY = "local_only";
constexpr const char *NETWORK_ID = "network_id";

// Behavior components
constexpr const char *UPDATE_FUNCTION = "update_function";
constexpr const char *RENDER_FUNCTION = "render_function";
constexpr const char *COLLISION_FUNCTION = "collision_function";
} // namespace ComponentType

/**
 * @brief Physics component data structure
 */
struct PhysicsComponent {
    bool enabled = false;
    bool gravityApplied = false;
    bool grounded = false;
    float mass = 1.0f;
    float inertia = 0.0f;
    float restitution = 0.1f;
    float staticFriction = 0.6f;
    float dynamicFriction = 0.4f;
    float angularVelocity = 0.0f;
    float inverseMass = 1.0f;
    float inverseInertia = 0.0f;
};

/**
 * @brief Networking component data structure
 */
struct NetworkComponent {
    bool networked = false;
    int ownerClientId = -1;
    bool localOnly = false;
    EntityID networkId = INVALID_ENTITY_ID;
    bool needsSync = false;
    uint64_t lastSyncTime = 0;
};

/**
 * @brief Rendering component data structure
 */
struct RenderComponent {
    bool visible = true;
    int textureId = -1;
    SDL_Color color = {255, 255, 255, 255};
    int currentFrame = 0;
    float alpha = 1.0f;
    bool flipHorizontal = false;
    bool flipVertical = false;
};

/**
 * @brief Transform component data structure
 */
struct TransformComponent {
    FloatPair position = {0.0f, 0.0f};
    FloatPair size = {1.0f, 1.0f};
    FloatPair scaling = {1.0f, 1.0f};
    float rotation = 0.0f;
    SDL_FRect hitbox = {0.0f, 0.0f, 0.0f, 0.0f};
};
