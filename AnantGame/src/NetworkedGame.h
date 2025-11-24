// this file was restructred from a file that had extensive AI assistance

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

    /**
     * \brief Toggles the state of the game recording.
     */
    void toggleRecording();

    Entity* getOrbEntity() { return orbEntity; }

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
    Entity* orbEntity;

    /** \brief Texture handle for brick assets. */
    int brickTextureID_;
    /** \brief Texture handle for sprite sheet assets. */
    int spriteTextureID_;
    /** \brief Texture id for mossy platform sprite (render resource handle) */
    int platformTextureID_;
    /** \brief Texture id for a power-up orb */
    int orbTextureID_;

    /** \brief Whether the initial create request was sent to the server. */
    bool requestedInitialCreate_ = false;
    /** \brief Initial spawn position for the player entity. */
    FloatPair initialSpawn_ = {300.0f, 100.0f}; // pick a sensible start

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

    /** \brief Left boundary for platform movement, in pixels. */
    const int leftLimit = 400;
    /** \brief Right boundary for platform movement, in pixels. */
    const int rightLimit = 1200;
    /** \brief Current movement direction for platform motion. */
    bool moveRight = true;

    int updateCounter = 0;

    /** \brief Moving platform entity pointer (owned elsewhere). */
    Entity *movingPlatform;
    /** \brief Vertically platform entity pointer (owned elsewhere). */
    Entity *movingPlatformVert;
    /** \brief Static platform entity pointer (owned elsewhere). */
    Entity *staticPlatform;

    /** \brief Entity ID of the cat character associated with this client. */
    Entity* cat;
    /** \brief Network manager handling socket I/O and protocol details. */
    NetworkManager networkManager_;

    PlayerController* playerController;
    ClientNetworkEvents* clientNetworkedEvents;

    /** \brief Replay-specific variables */
    ReplayManager replayManager_;
    bool inReplayMode_ = false;
    float replayTimeAccumulator_ = 0.0f; // For syncing playback
};
