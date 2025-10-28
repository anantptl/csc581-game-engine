// this file was restructred from a file that had extensive AI assistance

#pragma once
#include <SDL3/SDL.h>
#include <chrono>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "IGame.h"
#include "entity_id.h"
#include "Client_Files/JobSystem.h"
#include "Engine.h"
#include "Server_GameClient_Code/server_entry.h"
#include "Peer2Peer_GameClient_Files/PeerGameServerHandling.h"
#include "Server_GameClient_Code/Server_Object_Manager.h"
#include "debug_system.h"
#include "camera_manager.h"

/**
 * \class PeerGame
 * \brief Game mode that runs as a networked peer and synchronizes state with
 * other peers/server.
 */
class PeerGame : public IGame {
  public:
    /** \brief Perform any early one-time logging or diagnostics. */
    void firstWord() override;
    /**
     * \brief Initialize the peer game.
     * \return 0 on success, non-zero on failure.
     */
    int init() override;
    /**
     * \brief Variable-rate simulation step.
     * \param dtSeconds Delta time since last update in seconds.
     */
    void update(float dtSeconds) override;
    /**
     * \brief Fixed-rate simulation step (e.g., physics).
     * \param dtSeconds Fixed delta time in seconds.
     */
    void fixedUpdate(float dtSeconds) override;
    /** \brief Render the current frame. */
    void render() override;
    /** \brief Shutdown and release resources. */
    void end() override;

    void destroyOtherClientState();

    /**
     * \brief Apply authoritative state received from the server.
     * \param state Latest server state snapshot.
     */
    void applyServerState(const ServerState &state);

    /**
     * \brief Create a local entity from provided data without server
     * round-trip.
     * \param entityData Serialized entity data used for construction.
     * \return Pointer to the created entity, or nullptr on failure.
     */
    Entity *createLocalEntity(const NetStruct &entityData) const;

    /** \brief Get the local cat entity id (used by networking). */
    EntityID getCatID() const { return playerID; }

  private:
    // Members in PeerGame

    std::thread serverThread_;
    std::thread pollThread_;
    /** \brief This client's numeric identifier assigned by the server. */
    int clientId_ = -1;
    /** \brief Timestamp (ms since epoch) of the last applied server state. */
    uint64_t lastStateUpdate_ = 0;
    /** \brief Map from server entity key to local entity id. */
    std::unordered_map<uint64_t, EntityID> sid2lid_;
    /** \brief Map from local entity id to server entity key. */
    std::unordered_map<uint64_t, EntityID> lid2sid_;
    /** \brief Set of server-side entity keys that currently exist. */
    std::unordered_set<uint64_t> liveServerKeys;

    /** \brief Local and server ids for this client's primary entity. */
    EntityID myLocalId_, myServerId_;

    /** \brief Entities spawned during this session (local ids). */
    std::vector<EntityID> spawnedEntities;
    /** \brief Timepoint of previous frame. */
    std::chrono::steady_clock::time_point lastTime;
    /** \brief Timepoint of current frame. */
    std::chrono::steady_clock::time_point currentTime;
    /** \brief Accumulated delta time for variable-rate update. */
    float deltaTime;

    /** \brief Debounce delay between spawn requests. */
    std::chrono::milliseconds spawnDebounceDelay{200};
    /** \brief Debounce delay for constant scaling operations. */
    std::chrono::milliseconds constantScaleDebounceDelay{200};
    /** \brief This client's controllable entity id (local). */
    EntityID myEntityId_;

    /** \brief Texture id for brick sprite (renderer resource handle). */
    int brickTextureID_;
    /** \brief Texture id for character sprite (renderer resource handle). */
    int spriteTextureID_;
    /** \brief Texture id for mossy platform sprite (render resource handle) */
    int platformTextureID_;

    /** \brief Whether an initial create request has been sent. */
    bool requestedInitialCreate_ = false;
    /** \brief Initial spawn position for the player entity. */
    FloatPair initialSpawn_ = {300.0f, 100.0f};

    /** \brief True if connected to the network session. */
    // std::atomic<bool> networkConnected_{false};
    /** \brief Main run state for the game loop. */
    bool running = true;

    /** \brief Last time a spawn occurred. */
    std::chrono::steady_clock::time_point lastSpawnTime;
    /** \brief Last time a scale action occurred (milliseconds). */
    Uint32 lastScaleTime;
    /** \brief Last time a constant scale action occurred (milliseconds). */
    Uint32 lastConstantScaleTime;

    /** \brief Horizontal patrol left bound (world units). */
    const int leftLimit = 400;
    /** \brief Horizontal patrol right bound (world units). */
    const int rightLimit = 1200;
    /** \brief Current patrol direction flag. */
    bool moveRight = true;

    // Owned in GameServer.h
    /** \brief Moving platform entity pointer (owned elsewhere). */
    Entity *movingPlatform;
    /** \brief Vertically platform entity pointer (owned elsewhere). */
    Entity *movingPlatformVert;
    /** \brief Static platform entity pointer (owned elsewhere). */
    Entity *staticPlatform;

    /** \brief Local id of the moving platform entity. */
    EntityID movingPlatformID;
    /** \brief Local id of the vertically moving platform entity. */
    EntityID movingPlatformVertID;
    /** \brief Local id of the static platform entity. */
    EntityID staticPlatformID;

    /** \brief Local id of the cat entity controlled by this client. */
    EntityID playerID;
    /** \brief Network manager responsible for messaging and state sync. */
    NetworkManager networkManager_;
};
