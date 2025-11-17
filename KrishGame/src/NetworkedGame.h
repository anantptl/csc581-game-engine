#pragma once
#include "IGame.h"
#include "entity.h"
#include "entity_id.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstddef>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include "Client_Files/network_manager.h"
#include "camera_manager.h"
#include "Server_GameClient_Code/ReplayManager.h"

/**
 * \brief Class responsible for running KrishGame's networked game loop.
 *
 * Coordinates initialization, updates, rendering, teardown, and
 * synchronization of local state with server-provided state.
 * This is a standalone implementation, not extending MainProject's NetworkedGame.
 */
class NetworkedGame : public IGame {
  public:
    /**
     * \brief Print or emit the first word/banner for the game (debug/intro hook).
     */
    void firstWord(Engine* engine) override;

    /**
     * \brief Initialize the networked game and its resources.
     * @return 0 on success, non-zero on failure.
     */
    int init() override;

    /**
     * \brief Per-frame variable timestep update.
     * @param dtSeconds Delta time in seconds since the last frame.
     */
    void update(float dtSeconds) override;

    /**
     * \brief Fixed timestep update for deterministic simulation.
     * @param dtSeconds Fixed delta time in seconds.
     */
    void fixedUpdate(float dtSeconds) override;

    /**
     * \brief Render the current game state.
     */
    void render() override;


    /**
     * \brief Clean up resources and end the game.
     */
    void end() override;

    /**
     * \brief Apply authoritative state received from the server to the local world.
     * @param state Latest server state snapshot.
     */
    void applyServerState(const ServerState &state);

    /**
     * \brief Get the local ID of the player entity.
     * @return The entity ID of the player.
     */
    EntityID getPlayerID() const { return playerID; }

    /**
     * \brief Initializes the client to load and play a replay.
     * @param filename The name of the replay file to be read.
     * @return true if the replay was successfully loaded, otherwise false.
     */
    bool initForReplay(const std::string& filename);

    /**
     * \brief Seeks through the replay using a frame delta
     * @param frameDelta The difference in frame(s) to seek
     */
    void seekReplay(int frameDelta);

  private:
    /** \brief Client identifier assigned by the server, or -1 if unassigned. */
    int clientId_ = -1;
    /** \brief Timestamp (monotonic, ms since epoch or ticks) of the last applied server state. */
    uint64_t lastStateUpdate_ = 0;
    /** \brief Set of server entity UUIDs known to be alive in the latest snapshot. */
    std::unordered_set<__uint128_t> liveServerKeys;

    /** \brief Local and server entity IDs representing this client's avatar. */
    EntityID myLocalId_, myServerId_;

    /** \brief All entities spawned locally during the session. */
    std::vector<Entity*> spawnedEntities;
    /** \brief Timepoint of the previous frame. */
    std::chrono::steady_clock::time_point lastTime;
    /** \brief Timepoint of the current frame. */
    std::chrono::steady_clock::time_point currentTime;
    /** \brief Accumulated delta time in seconds. */
    float deltaTime;

    /** \brief Debounce delay when spawning entities to avoid rapid repeats. */
    std::chrono::milliseconds spawnDebounceDelay{200};
    /** \brief Debounce delay when applying constant scale changes. */
    std::chrono::milliseconds constantScaleDebounceDelay{200};

    /** \brief Texture handle for brick/platform assets. */
    int brickTextureID_;
    /** \brief Texture handle for sprite sheet assets. */
    int spriteTextureID_;
    /** \brief Texture handle for checkpoint flag. */
    int checkpointTextureID_;
    /** \brief Texture handle for enemy sprite sheet. */
    int enemyTextureID_;
    /** \brief Texture handle for checkpoint cup. */
    int checkpointCupTextureID_;

    /** \brief Whether the initial create request was sent to the server. */
    bool requestedInitialCreate_ = false;
    /** \brief Initial spawn position for the player entity. */
    FloatPair initialSpawn_ = {300.0f, 100.0f};

    /** \brief Current network connectivity status. */
    bool networkConnected_ = true;
    /** \brief Game loop running flag. */
    bool running = true;

    /** \brief Last time a scale change occurred. */
    std::chrono::steady_clock::time_point lastScaleTime;
    /** \brief Last time a constant scale change occurred. */
    std::chrono::steady_clock::time_point lastConstantScaleTime;

    /** \brief Local id of the player entity controlled by this client. */
    EntityID playerID;
    /** \brief Pointer to player entity for easy access. */
    Entity* playerEntity_ = nullptr;

    /** \brief Checkpoint entity ID. */
    EntityID checkpointID;
    /** \brief Enemy entity ID. */
    EntityID enemyID;
    /** \brief Checkpoint cup entity ID. */
    EntityID checkpointCupID;
    /** \brief Pointer to enemy entity for easy access. */
    Entity* enemyEntity_ = nullptr;

    /** \brief Enemy movement boundaries and state. */
    float enemyLeftLimit_ = 100.0f;
    float enemyRightLimit_ = 900.0f;
    float enemySpeed_ = 2.0f;
    bool enemyMoveRight_ = true;
    /** \brief Platform position for enemy to follow (if needed). */
    float platformY_ = 300.0f;

    /** \brief Spawn points, death zones, and boundaries. */
    std::vector<Entity*> spawnPoints;
    std::vector<Entity*> deathZones;
    std::vector<Entity*> sideScrollBoundaries;
    Entity* currentSpawnPoint = nullptr;


    /** \brief Network manager handling socket I/O and protocol details. */
    NetworkManager networkManager_;

    /** \brief Replay manager for recording and playback. */
    ReplayManager replayManager_;
    /** \brief Whether the game is in replay mode. */
    bool inReplayMode_ = false;
    /** \brief Accumulator for replay time synchronization. */
    float replayTimeAccumulator_ = 0.0f;

    /** \brief Helper methods for KrishGame-specific features. */
    void setupKrishGameEntities();
    void setupSpecialZones();
    void checkWinCondition();
    void checkEnemyCollision();
    void checkSpecialZoneCollisions();
    void teleportToSpawnPoint();
    void updateEnemyMovement(float dtSeconds);
};

