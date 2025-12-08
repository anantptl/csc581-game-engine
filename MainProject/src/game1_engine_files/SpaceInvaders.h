// this file was restructred from a file that had extensive AI assistance

#pragma once
#include "../IGame.h"
#include "../entity.h"
#include "../entity_id.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstddef>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../entity_manager.h"
#include "../camera_manager.h"

class ClientNetworkEvents;
class PlayerController;

class Engine;
/**
 * \brief Class responsible for running a networked game loop.
 *
 * Coordinates initialization, updates, rendering, teardown, and
 * synchronization of local state with server-provided state.
 */

struct Tile {
    Entity* entity;
    int type;
};

struct Bullet {
    Entity* entity;
    float lifeTime;
};

class SpaceInvaders : public IGame {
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

    static void SetRow(std::vector<std::vector<Tile>>& grid, int row, int newValue);

    static void SetColumn(std::vector<std::vector<Tile>>& grid, int col, int newValue);
  private:
    Engine* engine;
    int winTextureID;
    int loseTextureID;

    friend class PlayerController;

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
    std::vector<Entity*> collidables;
    std::vector<Entity*> collidies;
    std::vector<Bullet> bullets;
    /** \brief Timepoint of the previous frame. */
    std::chrono::steady_clock::time_point lastTime;
    /** \brief Timepoint of the current frame. */
    std::chrono::steady_clock::time_point currentTime;
    /** \brief Accumulated delta time in seconds. */
    float deltaTime;

    std::vector<std::vector<Tile>> grid;
    int enemy1TextureID;
    int enemy2TextureID;
    int enemy3TextureID;
    int bulletTextureID;

    constexpr static int tileSize = 32;
    constexpr static int rows = 18;
    constexpr static int cols = 16;

    std::vector<std::vector<Entity*>> enemies;
    constexpr static int enemies_per_row = 11;
    constexpr static int rows_of_enemies = 3;

    /** \brief Debounce delay when spawning entities to avoid rapid repeats. */
    std::chrono::milliseconds spawnDebounceDelay{200};
    /** \brief Debounce delay when applying constant scale changes. */
    std::chrono::milliseconds constantScaleDebounceDelay{200};

    /** \brief Texture handle for brick assets. */
    int voidTextureID;
    /** \brief Texture handle for sprite sheet assets. */
    int playerTextureID;

    /** \brief Whether the initial create request was sent to the server. */
    bool requestedInitialCreate_ = false;
    /** \brief Initial spawn position for the player entity. */
    FloatPair initialSpawn_ = {300.0f, 100.0f}; // pick a sensible start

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


    /** \brief Entity ID of the player associated with this client. */
    Entity* player;

    PlayerController* playerController;

    /** Replay-specific variables */
    bool inReplayMode_ = false;
    float replayTimeAccumulator_ = 0.0f; // For syncing playback

    int iceTextureID;
    float dtCounter = 0;

    void moveEnemies(float dt);
    bool enemyMoveRight;
    float moveSpeed = 20.0f;

    void shiftEnemiesDown();

    void fireEnemies();

    static bool chanceCalculator(int numerator, int denominator);

    float fireDelay = 0.2f;

    float fireWait = 0.0f;

    int killCount = 0;
};
