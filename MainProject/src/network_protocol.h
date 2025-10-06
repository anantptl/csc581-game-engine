
#pragma once
#include "entity_id.h"
#include "structs.h"
#include <cstdint>
#pragma pack(push, 1)

/* Client -> Server kinds (PUSH) */
enum class MsgType : uint16_t {
    MOVE_BATCH = 1,
    CREATE = 2,
    DESTROY = 3,
    DELTA_BATCH = 4
};

struct MsgHeader {
    uint16_t version;     // 1
    uint16_t type;        // MsgType
    uint32_t clientId;    // who sent this
    uint32_t count;       // items in payload
    uint64_t timestampMs; // client ms
};

struct NetEntitySnapshot { // for MOVE_BATCH
    int clientId;
    EntityID id;
    float posX, posY;
    float velX, velY;
    uint8_t flags; // 1=active
};

struct NetCreate { // for CREATE
    int clientId;
    float posX, posY;
    float scaleX, scaleY;
    int32_t textureId;
    int32_t framesInTexture;
    uint8_t physicsApplied; // 0/1
};

struct NetDestroy {
    EntityID id;
};

struct NetDelta { // (future)
    EntityID sourceId, targetId;
    float amount; // +heal / -damage
    uint8_t kind; // 0=hp
};

/* Server -> Client ("STATE" topic) */
struct StateHeader {
    uint64_t timestampMs;
    uint32_t entityCount;
};

struct StateEntity {
    EntityID id;
    OrderedPair scaling;
    float posX, posY;
    float velX, velY;
    int32_t ownerClientId; // -1 = server-owned
    uint8_t isActive;      // 0/1
    int32_t textureId;
};

#pragma pack(pop)