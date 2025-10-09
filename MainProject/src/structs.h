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
struct FloatPair {
    float x;
    float y;
};

/**
 * @brief int version of OrderedPair for grid coordinates
 */
struct IntPair {
    int x;
    int y;
};

/**
 * @brief Struct for simplicity
 */
struct Velocity {
    FloatPair direction;
    float magnitude;
};

/**
 * @brief Linear acceleration represented by direction and magnitude.
 */
struct Acceleration {
    FloatPair direction; // unit vector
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
 * @brief RGBA color with 8-bit channels.
 */
struct Color {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a;
};

/**
 * **NETWORKING**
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
 * **NETWORKING**
 * @struct EntityData
 * @brief Structure for entity data to be sent over network
 */
struct EntityData {
    EntityID entityid;
    FloatPair position;
    FloatPair velocity;
    FloatPair scaling;
    bool isActive;
    int clientId; /**< -1 for server-controlled entities */
    int textureid;
};

/**
 * **NETWORKING**
 * @struct ServerState
 * @brief Structure for server state data
 */
struct ServerState {
    std::vector<EntityData> entities;
    uint64_t timestamp;
};