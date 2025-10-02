#pragma once
#include <SDL3/SDL.h>
#include <atomic>
#include <mutex>
#include <string>

class Entity;
/**
 * @brief  this is used to define what shape an entity is. By default, an entity is a polygon and setup as a rectangle
 * with the dimensions of its texture.
 */
enum ShapeType {
    SHAPE_POLYGON,
    SHAPE_CIRCLE,
    SHAPE_ELLIPSE,
    NULL_SHAPE
};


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

struct Acceleration {
    OrderedPair direction;
    float magnitude;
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



struct CollisionManifold {
    bool colliding;
    float overlapX;
    float overlapY;
    int normalX;
    int normalY;
};

// struct representing RGBA color
struct Color {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a;
};

// used by functions to represent a world position contact point
struct ContactPoint {
    SDL_FPoint position;  // world-space contact point
};

struct CollisionInfo {
    bool colliding;
    SDL_FPoint normal;     // from A -> B (unit)
    float penetration;     // least penetration
    int contactCount = 0;  // 0..2
    ContactPoint contacts[2];
};

struct Pair
{
    Entity* A;
    Entity* B;
    CollisionInfo M;
};

struct Projection {
    float min;
    float max;
};

struct Edge {
    SDL_FPoint v1, v2; // endpoints in world space
    SDL_FPoint normal; // outward-facing unit normal
};

struct SharedData {
    std::atomic<size_t> nextJobIndex{0};

    std::string networkMessage;
    std::mutex networkMutex;
};


