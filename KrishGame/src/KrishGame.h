#pragma once
#include "IGame.h"
#include "entity.h"
#include "physics.h"
#include <vector>

/**
 * @class KrishGame
 * @brief Krish's custom game implementation using the game engine
 *
 * This class implements the IGame interface to create Krish's own game.
 * The engine will call init(), update(), fixedUpdate(), and render()
 * methods to run the game logic.
 */
class KrishGame : public IGame {
  public:
    /**
     * @brief Early banner/config hook called before engine initialization
     */
    void firstWord() override;
    /**
     * @brief Initialize your game - called once at startup
     * @return 0 on success, non-zero on failure
     *
     * Load textures, create initial entities, set up game state
     */
    int init() override;

    /**
     * @brief Update game logic - called every frame
     * @param dtSeconds Time elapsed since last frame in seconds
     *
     * Handle input, update game state, manage entities
     */
    void update(float dtSeconds) override;

    /**
     * @brief Fixed timestep update - called at 60 FPS
     * @param fixedDeltaTime Fixed timestep (1/60 second)
     *
     * Physics updates, collision detection, etc.
     */
    void fixedUpdate(float fixedDeltaTime) override;

    /**
     * @brief Render custom graphics - called every frame
     *
     * Any custom rendering beyond the entity system
     */
    void render() override;

  private:
    /**
     * @brief Game state variables
     */
    std::vector<Entity *> gameEntities;

    /**
     * @brief Texture IDs
     */
    int boxTextureID;
    int checkpointTextureID;
    int platformTextureID;

    /**
     * @brief Input debouncing
     */
    const Uint32 spawnDebounceDelay = 200;
    Uint32 lastSpawnTime;

    /**
     * @brief Game-specific variables
     */
    bool gameRunning;
    int score;
    int lives;
    bool playerAlive;

    /**
     * @brief Moving platform variables
     */
    float platformMoveTime;
    float platformMoveSpeed;
    int platformPathIndex;
    float platformPathProgress;
    std::vector<OrderedPair> platformPath;

    /**
     * @brief Helper methods
     */
    void handleInput();
    void updateGameState(float dtSeconds);
    void checkCollisions();
    void resolveCollision(Entity *entityA, Entity *entityB, size_t indexA,
                          size_t indexB);
    void resolveBoxPlatformCollision(Entity *box, Entity *platform);
    void resolveBoxBoxCollision(Entity *boxA, Entity *boxB);
    void resolveBoxCheckpointCollision(Entity *box, Entity *checkpoint);
    void spawnBox();
    void createStaticPlatforms();
    void createMovingPlatform();
    void updateMovingPlatform(float dtSeconds);
};
