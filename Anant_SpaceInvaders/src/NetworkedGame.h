// this file was restructred from a file that had extensive AI assistance

#pragma once
#include <SDL3/SDL.h>
#include <chrono>
#include <cstddef>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "IGame.h"
#include "entity.h"
#include "entity_id.h"
// #include "entity_manager.h"
#include "Client_Files/network_manager.h"
#include "camera_manager.h"
#include "Server_GameClient_Code/ReplayManager.h"

struct Projectile {
    Entity* projectileEntity;
    int lifetime;
    int originator; // 0 for player, 1 for enemy
};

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
    friend class PlayerController;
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
     * \brief Create a new local entity from provided data.
     * @param entityData The data describing the entity to create.
     * @return Pointer to the created entity, or nullptr on failure.
     */
    Entity *createLocalEntity(const NetStruct &entityData) const;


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

    /** \brief Texture handle for brick assets. */
    int brickTextureID_;
    /** \brief Texture handle for sprite sheet assets. */
    int spriteTextureID_;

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

    /** \brief Left boundary for player movement, in pixels. */
    const int leftLimit_ = 200;
    /** \brief Right boundary for player movement, in pixels. */
    const int rightLimit_ = 1400;

    /** \brief Entity ID of the player associated with this client. */
    Entity* player;
    /** \brief Network manager handling socket I/O and protocol details. */
    NetworkManager networkManager_;

    PlayerController* playerController;
    ClientNetworkEvents* clientNetworkedEvents;

    /** Replay-specific variables */
    ReplayManager replayManager_;
    bool inReplayMode_ = false;
    float replayTimeAccumulator_ = 0.0f; // For syncing playback





    /**
     * SpaceInvader Vars
     */
    int score_;
    int gameOver = false;

    /** \brief Texture handle for Space Invader Enemies */
    std::vector<int> enemyTextureIDs_;
    // Keeps track of the enemyEntities
    std::vector<Entity*> enemyEntities_;
    std::vector<Projectile> projectileList_;

    int projectileTextureID_;

    void spawnEnemies();
    void updateEnemies(float dt);
    void addProjectile(Entity* projEntity, int originator);
    void updateProjectiles(float dt);
    void handleGameCollision(Entity* A, Entity* B);
    void destroyEntity(Entity* e);

    // Helpers to identify entity types
    Projectile* getProjectileData(Entity* e);
    bool isEnemy(Entity* e);
    bool isPlayer(Entity* e);



    // Grid Configuration
    const int enemyRows_ = 3;
    const int enemyCols_ = 8;
    const float startX_ = 100.0f;
    const float startY_ = 50.0f;
    const float spacingX_ = 150.0f;
    const float spacingY_ = 150.0f;

    // Movement Logic
    float moveTimer_ = 0.0f;
    float moveInterval_ = 1.0f; // Enemies move once every second (classic feel)
    float enemyMoveSpeed_ = 20.0f; // Horizontal jump distance
    float enemyDropSpeed_ = 20.0f; // Vertical drop distance
    int enemyMoveDirection_ = 1;   // 1 for right, -1 for left
    bool shouldDrop_ = false;      // Flag to trigger dropping down

    int playerLives = 1;
    bool wonGame = false;
    bool lockGame = false;
};
