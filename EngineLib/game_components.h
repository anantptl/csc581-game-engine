#pragma once

#include "../MainProject/src/Component.h"
#include "../MainProject/src/data_structs.h"
#include "../MainProject/src/network_structs.h"

// Additional input key definitions for player controls
enum AdditionalKeyID {
    W_KEY = 100,    /**< W key for player movement */
    A_KEY = 101,    /**< A key for player movement */
    S_KEY = 102,    /**< S key for player movement */
    D_KEY = 103,    /**< D key for player movement */
    SPACE_KEY = 104 /**< Space key for jumping */
};

// Player control component for handling input and movement
struct PlayerController : public Component {
    float moveSpeed = 200.0f;         // pixels per second
    float jumpForce = 400.0f;         // jump velocity
    bool isGrounded = false;          // whether player is on ground
    bool canJump = true;              // whether player can jump
    float groundCheckDistance = 5.0f; // distance to check for ground

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override {
        return "PlayerController";
    };
};

// Moving platform component for patterned movement
struct MovingPlatform : public Component {
    enum MovementType { HORIZONTAL, VERTICAL, CIRCULAR };

    MovementType movementType = HORIZONTAL;
    float moveSpeed = 50.0f; // pixels per second
    float range = 200.0f;    // distance to move
    float centerX = 0.0f;    // center point for movement
    float centerY = 0.0f;
    float angle = 0.0f;      // current angle for circular movement
    float radius = 100.0f;   // radius for circular movement
    bool moveForward = true; // direction for linear movement

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override {
        return "MovingPlatform";
    };
};

// Spawn point component for player respawn locations
struct SpawnPoint : public Component {
    int spawnPointID = 0; // unique identifier
    bool isActive = true; // whether this spawn point is active

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override { return "SpawnPoint"; };
};

// Death zone component for boundaries that kill players
struct DeathZone : public Component {
    int targetSpawnPointID = 0; // which spawn point to teleport to
    bool isActive = true;       // whether this death zone is active

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override { return "DeathZone"; };
};

// Side-scrolling boundary component
struct ScrollBoundary : public Component {
    enum ScrollDirection {
        LEFT_TO_RIGHT,
        RIGHT_TO_LEFT,
        TOP_TO_BOTTOM,
        BOTTOM_TO_TOP
    };

    ScrollDirection direction = LEFT_TO_RIGHT;
    float scrollSpeed = 100.0f;    // pixels per second
    float scrollDistance = 500.0f; // how far to scroll
    bool isActive = true;

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override {
        return "ScrollBoundary";
    };
};

// Camera component for following player
struct Camera : public Component {
    EntityID targetEntityID;  // entity to follow
    float followSpeed = 5.0f; // how fast to follow
    float offsetX = 0.0f;     // offset from target
    float offsetY = 0.0f;
    bool isActive = true;

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override { return "Camera"; };
};

// P2P Networking Components

// Network synchronization component for P2P entities
struct NetworkSync : public Component {
    int ownerClientId = -1;       // which client owns this entity
    bool isAuthoritative = false; // whether this client has authority
    uint64_t lastSyncTime = 0;    // last time entity was synchronized
    float syncInterval = 0.1f;    // how often to sync (seconds)
    bool needsSync = true;        // whether entity needs to be synced

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override {
        return "NetworkSync";
    };
};

// P2P connection management component
struct P2PConnection : public Component {
    std::string peerAddress = "127.0.0.1"; // peer IP address
    int pullPort = 5555;                   // port for receiving data
    int pubPort = 5556;                    // port for sending data
    bool isConnected = false;              // connection status
    float reconnectInterval = 5.0f;        // how often to try reconnecting
    uint64_t lastReconnectAttempt = 0;     // last reconnect attempt time

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override {
        return "P2PConnection";
    };
};

// Entity replication component for P2P
struct EntityReplication : public Component {
    bool shouldReplicate = true; // whether this entity should be replicated
    bool isReplicated = false;   // whether entity is currently replicated
    uint64_t replicationId = 0;  // unique ID for replication
    std::vector<int> subscribedClients; // clients subscribed to this entity

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override {
        return "EntityReplication";
    };
};

// P2P state management component
struct P2PStateManager : public Component {
    ServerState lastKnownState;        // last known server state
    uint64_t lastStateUpdate = 0;      // timestamp of last state update
    bool needsStateUpdate = true;      // whether state needs updating
    float stateUpdateInterval = 0.05f; // how often to update state (20 FPS)

    void init() override;
    void update(float deltaTime) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override {
        return "P2PStateManager";
    };
};