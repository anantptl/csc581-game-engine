// this file has minor AI assistance

#pragma once
#include <SDL3/SDL.h>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include "entity_id.h"

class Entity;
/**
 * @brief  this is used to define what shape an entity is. By default, an entity
 * is a polygon and setup as a rectangle with the dimensions of its texture.
 */
enum ShapeType { SHAPE_POLYGON, SHAPE_CIRCLE, SHAPE_ELLIPSE, NULL_SHAPE };

/**
 * @brief General purpose struct for ordered pairs for readability and
 * simplicity
 */
struct OrderedPair {
    float x;
    float y;
};

/**
 * @brief int version of OrderedPair for grid coordinates
 */
struct GridPair {
    int x;
    int y;
};

/**
 * @brief Struct for simplicity
 */
struct Velocity {
    OrderedPair direction;
    float magnitude;
};

/**
 * @brief Linear acceleration represented by direction and magnitude.
 */
struct Acceleration {
    OrderedPair direction; // unit vector
    float magnitude;       // units per second^2
};

/**
 * @brief For texture management
 */
struct Texture {
    int framesInTexture;
    SDL_Texture *texture = nullptr;
    SDL_FRect srcRect;
    SDL_FRect dstRect;
};

/**
 * @brief Overlap details computed by a basic AABB/shape collision test.
 */
struct CollisionManifold {
    bool colliding; // true if an overlap is detected
    float overlapX; // penetration along X axis
    float overlapY; // penetration along Y axis
    int normalX;    // collision normal X component (-1, 0, 1)
    int normalY;    // collision normal Y component (-1, 0, 1)
};

/**
 * @brief RGBA color with 8-bit channels.
 */
struct Color {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a;
};

/**
 * @brief World-space contact point on a collision manifold.
 */
struct ContactPoint {
    SDL_FPoint position; // world-space contact point
};

/**
 * @brief Detailed collision result between two shapes.
 */
struct CollisionInfo {
    bool colliding;           // true if shapes intersect
    SDL_FPoint normal;        // contact normal from A -> B (unit)
    float penetration;        // least penetration depth
    int contactCount = 0;     // number of valid contact points (0..2)
    ContactPoint contacts[2]; // up to two contact points
};

/**
 * @brief Entity pair and their computed collision information.
 */
struct Pair {
    Entity *A;
    Entity *B;
    CollisionInfo M;
};

/**
 * @brief Scalar projection interval of a shape onto an axis.
 */
struct Projection {
    float min;
    float max;
};

/**
 * @brief Edge segment with outward-facing unit normal.
 */
struct Edge {
    SDL_FPoint v1, v2; // endpoints in world space
    SDL_FPoint normal; // outward-facing unit normal
};

/**
 * @brief Shared state used across worker threads and network systems.
 *
 * Encapsulates atomic job distribution and a synchronized network message
 * buffer.
 */
struct SharedData {
    /**
     * @brief Monotonically increasing index for distributing jobs among
     * workers.
     *
     * Accessed atomically to avoid data races when multiple threads claim work.
     */
    std::atomic<size_t> nextJobIndex{0};

    /**
     * @brief Temporary storage for the latest network message payload.
     *
     * Guard all reads/writes with @ref networkMutex.
     */
    std::string networkMessage;
    /**
     * @brief Mutex protecting access to @ref networkMessage.
     */
    std::mutex networkMutex;
};

/**
 * @enum MessageType
 * @brief Message types for client-server communication
 */
enum class MessageType {
    CLIENT_REGISTER = 1,
    CLIENT_MOVEMENT = 2,
    SERVER_STATE_UPDATE = 3,
    CLIENT_DISCONNECT = 4
};

/**
 * @struct ClientMovement
 * @brief Structure for client movement data
 */
struct ClientMovement {
    int clientId;
    float x, y;
    float velocityX, velocityY;
    uint64_t timestamp;
};

/**
 * @struct EntityData
 * @brief Structure for entity data to be sent over network
 */
struct EntityData {
    EntityID entityid;
    OrderedPair position;
    OrderedPair velocity;
    OrderedPair scaling;
    bool isActive;
    int clientId; /**< -1 for server-controlled entities */
    int textureid;
};

/**
 * @struct ServerState
 * @brief Structure for server state data
 */
struct ServerState {
    std::vector<EntityData> entities;
    uint64_t timestamp;
};