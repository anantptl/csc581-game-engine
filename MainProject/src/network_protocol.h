// this file was created with major AI Assistance

#pragma once
#include "entity_id.h"
#include "structs.h"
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
    DELTA_BATCH = 4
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
 * @struct NetEntitySnapshot
 * @brief Movement snapshot used in MOVE_BATCH messages.
 */
struct NetEntitySnapshot {
    /** Client that owns the entity. */
    int clientId;
    /** Unique entity identifier. */
    EntityID id;
    /** World position (x, y). */
    float posX, posY;
    /** World velocity (x, y). */
    float velX, velY;
    /** Bit flags; bit 0 indicates active state (1 = active). */
    uint8_t flags;
};

/**
 * @struct NetCreate
 * @brief Payload for CREATE requests.
 */
struct NetCreate {
    /** Client requesting creation (will be the owner). */
    int clientId;
    /** Initial world position (x, y). */
    float posX, posY;
    /** Visual scaling factors (x, y). */
    float scaleX, scaleY;
    /** Texture identifier to render with. */
    int32_t textureId;
    /** Number of frames contained in the texture (for animation). */
    int32_t framesInTexture;
    /** Whether physics should be applied (0 = no, 1 = yes). */
    uint8_t physicsApplied;
};

/**
 * @struct NetDestroy
 * @brief Payload for DESTROY requests.
 */
struct NetDestroy {
    EntityID id;
};

/**
 * @struct NetDelta
 * @brief Delta change message (e.g., heal or damage). May be extended.
 */
struct NetDelta {
    /** Source and target entities for the delta. */
    EntityID sourceId, targetId;
    /** Magnitude of change; positive heals, negative damages. */
    float amount;
    /** Kind discriminator; 0 = hit points. */
    uint8_t kind;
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

/**
 * @struct StateEntity
 * @brief Server-sent entity state within a state frame.
 */
struct StateEntity {
    /** Unique entity identifier. */
    EntityID id;
    /** Visual scaling factors. */
    FloatPair scaling;
    /** World position (x, y). */
    float posX, posY;
    /** World velocity (x, y). */
    float velX, velY;
    /** Owning client id; -1 indicates server-owned. */
    int32_t ownerClientId;
    /** Whether the entity is active (0 = no, 1 = yes). */
    uint8_t isActive;
    /** Texture identifier used to render this entity. */
    int32_t textureId;
};

