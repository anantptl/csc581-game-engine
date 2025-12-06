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
#include "Client_Files/network_manager.h"
#include "camera_manager.h"
#include "Server_GameClient_Code/ReplayManager.h"

class ClientNetworkEvents;
class PlayerController;

class Engine;
/**
 * \brief Class responsible for running a networked game loop.
 *
 * Coordinates initialization, updates, rendering, teardown, and
 * synchronization of local state with server-provided state.
 */
class NetworkedGame : public IGame {
  public:
    /**
     * \brief Print or emit the first word/banner for the game (debug/intro
     * hook).
     */
    void firstWord(Engine *engine) override;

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
     * \brief Apply authoritative state received from the server to the local
     * world.
     * @param state Latest server state snapshot.
     */
    void applyServerState(const ServerState &state);

    /**
     * \brief Create a new local entity from provided data.
     * @param entityData The data describing the entity to create.
     * @return Pointer to the created entity, or nullptr on failure.
     */
    Entity *createLocalEntity(const NetStruct &entityData) const;

    /**
     * \brief Get the local ID of the cat entity (used for
     * networking/ownership).
     * @return The entity ID of the cat.
     */

    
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
    Engine* engine;

    /** \brief Client identifier assigned by the server, or -1 if unassigned. */
    int clientId_ = -1;
    /** \brief Timestamp (monotonic, ms since epoch or ticks) of the last
     * applied server state. */
    uint64_t lastStateUpdate_ = 0;
    /** \brief Set of server entity keys known to be alive in the latest
     * snapshot. */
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
    /** \brief Cached entity ID for this client's primary entity. */
    Entity playerEntity;

    /** \brief Texture handles for fruit balls. */
    std::vector<int> fruitTextureIDs_;
    /** \brief Texture ID for the player character (Mask Dude). */
    int playerTextureID_ = -1;

    /** \brief Whether the initial create request was sent to the server. */
    bool requestedInitialCreate_ = false;
    /** \brief Initial spawn position for the player entity. */
    FloatPair initialSpawn_ = {300.0f, 100.0f};

    /** \brief Current network connectivity status. */
    bool networkConnected_ = true;
    /** \brief Game loop running flag. */
    bool running = true;

    /** \brief Last time an entity spawn was requested. */
    std::chrono::steady_clock::time_point lastSpawnTime;
    /** \brief Last time a scale change occurred (SDL ticks). */
    Uint32 lastScaleTime;
    /** \brief Last time a constant scale change occurred (SDL ticks). */
    Uint32 lastConstantScaleTime;

    /** \brief List of active fruit ball entities. */
    std::vector<Entity*> fruitBalls_;
    /** \brief Pointer to the apple ball (spawned at top, can be dropped). */
    Entity* appleBall_ = nullptr;
    /** \brief Whether the apple has been dropped (gravity enabled). */
    bool appleDropped_ = false;
    /** \brief List of fruit platform entities. */
    std::vector<Entity*> collectibleFruits_;
    /** \brief Whether the game is over (won or lost). */
    bool gameOver_ = false;
    /** \brief Current game score. */
    int score_ = 0;
    /** \brief Whether score has been outputted. */
    bool scoreOutputted_ = false;
    /** \brief Network manager handling socket I/O and protocol details. */
    NetworkManager networkManager_;

    ClientNetworkEvents* clientNetworkedEvents;

    /** \brief Player controller for handling input. */
    PlayerController* playerController = nullptr;

    /** Replay-specific variables */
    ReplayManager replayManager_;
    bool inReplayMode_ = false;
    float replayTimeAccumulator_ = 0.0f;

    /** \brief List of active bullet entities. */
    std::vector<Entity*> bullets_;
    /** \brief Current bullet trajectory angle in radians (0 = straight up, positive = clockwise). */
    float bulletTrajectoryAngle_ = 0.0f;
    /** \brief Bullet speed in pixels per second. */
    float bulletSpeed_ = 400.0f;
    /** \brief Last time a bullet was spawned (for debouncing). */
    std::chrono::steady_clock::time_point lastBulletSpawnTime_;
    /** \brief Debounce delay for bullet spawning. */
    std::chrono::milliseconds bulletSpawnDebounceDelay{150};
};

