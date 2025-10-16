// this file was created with major AI Assistance

#pragma once
#include "entity_id.h"
#include "data_structs.h"
#include <cstdint>

/**
 * @enum MsgType
 * @brief Client-to-server push message kinds.
 */
enum class MsgType : uint16_t {
    /** Batch of movement snapshots. */
    MOVE_BATCH = 1,
    /** Request to create an entity. */
    CREATE = 2,
    /** Request to destroy an entity. */
    DESTROY = 3,
    /** Batch of delta updates (e.g., damage/heal). */
    DELTA_BATCH = 4,
    /** Server kill command */
    KILL = 5
};

/**
 * @struct MsgHeader
 * @brief Common header that prefixes client push messages.
 */
struct MsgHeader {
    /** Protocol version. Expected to be 1. */
    uint16_t version;
    /** Message kind, see MsgType. */
    uint16_t type;
    /** Originating client identifier. */
    uint32_t clientId;
    /** Number of items in the payload following the header. */
    uint32_t count;
    /** Client-side timestamp in milliseconds. */
    uint64_t timestampMs;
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

/**
 * @struct NetStruct
 * @brief Payload for CREATE requests.
 */
struct NetStruct {
    /** Client requesting creation (will be the owner). */
    int32_t ownerClientId;
    /** Initial world position (x, y). */
    FloatPair position;
    /** World velocity (x, y). */
    FloatPair velocity;
    /** Visual scaling factors. */
    FloatPair scaling;
    /** Texture identifier to render with. */
    int32_t textureId;
    /** Number of frames contained in the texture (for animation). */
    int32_t framesInTexture;
    /** Whether physics should be applied (0 = no, 1 = yes). */
    uint8_t physicsApplied;
    /** Whether the entity is active (0 = no, 1 = yes). */
    uint8_t isActive;
    /** EntityID of the object */
    EntityID id;

};

/**
 * @struct StateHeader
 * @brief Server-to-client state frame header.
 */
struct StateHeader {
    /** Server-side timestamp in milliseconds. */
    uint64_t timestampMs;
    /** Number of entities serialized in the frame. */
    uint32_t entityCount;
};

