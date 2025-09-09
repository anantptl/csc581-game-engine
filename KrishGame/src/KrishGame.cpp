#include "KrishGame.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include "Engine.h"

/**
 * @brief Initialize Krish's game - called once at startup
 * @return 0 on success, non-zero on failure
 */
int KrishGame::init() {
    /**
     * @brief Initialize random seed for spawning
     */
    srand(static_cast<unsigned int>(time(nullptr)));
    
    /**
     * @brief Load textures using only the specified media files
     * @details All media sources are from the KrishGame/media/ directory as required
     */
    boxTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/Items/Boxes/Box2/Idle.png");
    checkpointTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/Items/Checkpoints/Checkpoint/Checkpoint (Flag Out) (64x64).png");
    platformTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/Traps/Falling Platforms/On (32x10).png");
    
    /**
     * @brief Check if textures loaded successfully - fail if any texture fails to load
     */
    if (boxTextureID == -1) {
        std::cerr << "Error: Failed to load box texture from KrishGame/media/" << std::endl;
        return 1;
    }
    
    if (checkpointTextureID == -1) {
        std::cerr << "Error: Failed to load checkpoint texture from KrishGame/media/" << std::endl;
        return 1;
    }
    
    if (platformTextureID == -1) {
        std::cerr << "Error: Failed to load platform texture from KrishGame/media/" << std::endl;
        return 1;
    }
    
    /**
     * @brief Initialize game state variables
     */
    lastSpawnTime = 0;
    gameRunning = true;
    score = 0;
    lives = 3;
    playerAlive = true;
    
    /**
     * @brief Initialize moving platform with complex path
     * @details Platform moves at 60 pixels per second
     */
    platformMoveTime = 0.0f;
    platformMoveSpeed = 60.0f;
    platformPathIndex = 0;
    platformPathProgress = 0.0f;
    
    /**
     * @brief Define a complex path with multiple waypoints
     * @details Creates a looped path for the moving platform
     */
    platformPath = {
        {200.0f, 350.0f},
        {400.0f, 300.0f},
        {600.0f, 350.0f},
        {500.0f, 250.0f},
        {300.0f, 200.0f},
        {200.0f, 350.0f}
    };
    
    /**
     * @brief Create static platforms first
     */
    createStaticPlatforms();
    
    /**
     * @brief Create moving platform
     */
    createMovingPlatform();
    
    /**
     * @brief Player will be spawned with space key - not created initially
     */
    
    /**
     * @brief Create checkpoint flag with animation (26 frames)
     * @details Positioned high up as final goal
     */
    Entity* checkpoint = entityManager.instantiateEntity(
        {600.0f, 200.0f},
        {1.0f, 1.0f},
        checkpointTextureID,
        26
    );
    
    if (checkpoint) {
        checkpoint->physicsApplied = false;
        gameEntities.push_back(checkpoint);
        std::cout << "Checkpoint created with flag animation!" << std::endl;
    }
    
    /**
     * @brief Physics System Rationale
     * @details 
     * - Player: physicsApplied = true (affected by gravity for realistic platformer movement)
     * - Boxes: physicsApplied = true (affected by gravity, fall naturally)
     * - Platforms: physicsApplied = false (static objects, not affected by gravity)
     * - Moving Platform: physicsApplied = false (manually controlled movement, not physics-based)
     * - Checkpoint: physicsApplied = false (static goal object)
     * This creates a realistic game world where dynamic objects fall due to gravity
     * while static objects remain fixed in place.
     */
    
    /**
     * @brief Input System Design Documentation
     * @details The game uses an abstract input system that maps physical keys to game actions.
     * This allows for easy remapping and platform-independent input handling.
     * 
     * Input Mapping:
     * - W/UP: Jump (only when on ground)
     * - A/LEFT: Move left
     * - S/DOWN: Not used (could be used for crouch in future)
     * - D/RIGHT: Move right
     * - SPACE: Spawn new box
     * - Q: Cycle proportional scaling modes (1x, 0.75x, 0.5x)
     * - E: Cycle constant scaling modes (different window sizes)
     * - R: Reset game
     *
     * Input Rationale:
     * - WASD provides intuitive movement for platformer games
     * - Space for spawning creates easy access to game mechanics
     * - Q/E for scaling allows easy demonstration of engine features
     * - R for reset provides quick recovery from death state
     */
    
    std::cout << "=== Krish's Platformer Game ===" << std::endl;
    std::cout << "SPACE - Spawn box" << std::endl;
    std::cout << "WASD - Move first box (W=Jump, A/D=Left/Right)" << std::endl;
    std::cout << "Q - Cycle proportional scaling modes (1x, 0.75x, 0.5x)" << std::endl;
    std::cout << "E - Cycle constant scaling modes (different window sizes)" << std::endl;
    std::cout << "R - Reset game" << std::endl;
    std::cout << "Move the box to jump on platforms!" << std::endl;
    std::cout << "=========================" << std::endl;
    
    return 0;
}

/**
 * @brief Update game logic - called every frame
 * @param dtSeconds Time elapsed since last frame in seconds
 */
void KrishGame::update(float dtSeconds) {
    /**
     * @brief Only update if player is alive
     */
    if (playerAlive) {
        /**
         * @brief Handle input
         */
        handleInput();
        
        /**
         * @brief Update moving platform
         */
        updateMovingPlatform(dtSeconds);
        
        /**
         * @brief Update game state
         */
        updateGameState(dtSeconds);
        
        /**
         * @brief Check collisions
         */
        checkCollisions();
    }
}

/**
 * @brief Fixed timestep update - called at 60 FPS
 * @param fixedDeltaTime Fixed timestep (1/60 second)
 */
void KrishGame::fixedUpdate(float fixedDeltaTime) {
    /**
     * @brief Physics updates, collision detection, etc.
     * @details This runs at a consistent 60 FPS regardless of frame rate
     */
}

/**
 * @brief Render custom graphics - called every frame
 */
void KrishGame::render() {
    /**
     * @brief Any custom rendering beyond the entity system
     * @details For now, the entity system handles all rendering
     */
}

/**
 * @brief Handle player input
 */
void KrishGame::handleInput() {
    inputHandler inputManager;
    
    /**
     * @brief Reset game if player is dead (using abstract input system)
     */
    if (!playerAlive && inputManager.keyPressed(RESET)) {
        resetGame();
        return;
    }
    
    /**
     * @brief Control the most recently spawned box with WASD if any boxes exist
     * @details Check if we have boxes (after platforms + checkpoint)
     */
    if (gameEntities.size() > 5) {
        Entity* controlledBox = gameEntities[gameEntities.size() - 1];
        if (controlledBox) {
            /**
             * @brief Box movement with gravity
             */
            float moveSpeed = 250.0f;
            float jumpForce = 450.0f;
            
            /**
             * @brief Horizontal movement - Use direct velocity values for physics entities
             */
            if (inputManager.keyPressed(LEFT)) {
                controlledBox->velocity->direction.x = -moveSpeed;
            } else if (inputManager.keyPressed(RIGHT)) {
                controlledBox->velocity->direction.x = moveSpeed;
            } else {
                /**
                 * @brief Apply friction for more realistic movement
                 */
                controlledBox->velocity->direction.x *= 0.85f;
                if (abs(controlledBox->velocity->direction.x) < 1.0f) {
                    controlledBox->velocity->direction.x = 0.0f;
                }
            }
            
            /**
             * @brief Jump (only if on ground)
             */
            bool isOnGround = false;
            for (size_t i = 0; i < 4; i++) {
                Entity* platform = gameEntities[i];
                if (!platform) continue;
                
                if (Physics::isAABBIntersecting(controlledBox->hitbox, platform->hitbox)) {
                    /**
                     * @brief Check if box is on top of platform (more lenient condition)
                     */
                    if (controlledBox->position->y + 16.0f <= platform->position->y + 10.0f) {
                        isOnGround = true;
                        break;
                    }
                }
            }
            
            if (inputManager.keyPressed(UP) && isOnGround) {
                controlledBox->velocity->direction.y = -jumpForce;
            }
        }
    }
    
    /**
     * @brief Spawn box with debouncing
     */
    if (inputManager.keyPressed(SPAWN)) {
        Uint32 now = SDL_GetTicks();
        if (now - lastSpawnTime > spawnDebounceDelay) {
            spawnBox();
            lastSpawnTime = now;
        }
    }
    
    /**
     * @brief Window scaling controls with visual feedback
     */
    static Uint32 lastScaleTime = 0;
    static Uint32 lastConstantScaleTime = 0;
    Uint32 currentTime = SDL_GetTicks();
    
    if (inputManager.keyPressed(SCALE) && (currentTime - lastScaleTime > 200)) {
        windowManager.cycleScalingMode();
        lastScaleTime = currentTime;
        std::cout << "Proportional scaling mode changed!" << std::endl;
    }
    
    if (inputManager.keyPressed(CONSTANT_SCALE) && (currentTime - lastConstantScaleTime > 200)) {
        windowManager.cycleConstantScalingMode();
        lastConstantScaleTime = currentTime;
        std::cout << "Constant scaling mode changed!" << std::endl;
    }
}

/**
 * @brief Update game state
 * @param dtSeconds Time elapsed since last frame
 */
void KrishGame::updateGameState(float dtSeconds) {
    /**
     * @brief Update score, lives, game state, etc.
     * @details For now, just keep track of entity count
     */
    static int lastEntityCount = 0;
    int currentEntityCount = entityManager.getEntities().size();
    
    if (currentEntityCount != lastEntityCount) {
        std::cout << "Active entities: " << currentEntityCount << std::endl;
        lastEntityCount = currentEntityCount;
    }
}

/**
 * @brief Check for collisions between all entities
 * 
 * Comprehensive Collision Detection and Resolution:
 * 1. Boxes vs Platforms: Landing collision - boxes can land on platforms
 * 2. Boxes vs Boxes: Physics collision - boxes can push each other
 * 3. Boxes vs Checkpoint: Goal collision - reaching the flag
 * 4. Moving Platform vs Boxes: Dynamic platform interaction
 * 
 * The collision system uses AABB (Axis-Aligned Bounding Box) detection
 * which is efficient and suitable for rectangular game objects.
 * 
 * Resolution Strategy:
 * - Landing collisions: Position correction to prevent falling through platforms
 * - Box collisions: Physics-based pushing and bouncing
 * - Checkpoint collisions: Goal achievement
 */
void KrishGame::checkCollisions() {
    /**
     * @brief Check all entities vs all other entities (comprehensive collision detection)
     */
    for (size_t i = 0; i < gameEntities.size(); i++) {
        Entity* entityA = gameEntities[i];
        if (!entityA) continue;
        
        for (size_t j = i + 1; j < gameEntities.size(); j++) {
            Entity* entityB = gameEntities[j];
            if (!entityB) continue;
            
            if (Physics::isAABBIntersecting(entityA->hitbox, entityB->hitbox)) {
                resolveCollision(entityA, entityB, i, j);
            }
        }
    }
}

/**
 * @brief Resolve collision between two entities
 * @param entityA First entity
 * @param entityB Second entity  
 * @param indexA Index of first entity in gameEntities array
 * @param indexB Index of second entity in gameEntities array
 */
void KrishGame::resolveCollision(Entity* entityA, Entity* entityB, size_t indexA, size_t indexB) {
    /**
     * @brief Determine entity types based on their indices
     */
    bool aIsPlatform = (indexA < 4);
    bool bIsPlatform = (indexB < 4);
    bool aIsCheckpoint = (indexA == 4);
    bool bIsCheckpoint = (indexB == 4);
    bool aIsBox = (indexA > 4);
    bool bIsBox = (indexB > 4);
    
    /**
     * @brief Box vs Platform collision (landing)
     */
    if (aIsBox && bIsPlatform) {
        resolveBoxPlatformCollision(entityA, entityB);
    } else if (bIsBox && aIsPlatform) {
        resolveBoxPlatformCollision(entityB, entityA);
    }
    
    /**
     * @brief Box vs Box collision (physics interaction)
     */
    if (aIsBox && bIsBox) {
        resolveBoxBoxCollision(entityA, entityB);
    }
    
    /**
     * @brief Box vs Checkpoint collision (goal achievement)
     */
    if (aIsBox && bIsCheckpoint) {
        resolveBoxCheckpointCollision(entityA, entityB);
    } else if (bIsBox && aIsCheckpoint) {
        resolveBoxCheckpointCollision(entityB, entityA);
    }
}

/**
 * @brief Resolve collision between a box and a platform
 * @param box The box entity
 * @param platform The platform entity
 */
void KrishGame::resolveBoxPlatformCollision(Entity* box, Entity* platform) {
    /**
     * @brief Landing Collision Resolution: Only handle vertical collision
     */
    if (box->velocity->direction.y > 0) {
        /**
         * @brief Only stop vertical velocity if falling down
         */
        box->velocity->direction.y = 0;
        box->position->y = platform->position->y - 32.0f;
    }
}

/**
 * @brief Resolve collision between two boxes
 * @param boxA First box entity
 * @param boxB Second box entity
 */
void KrishGame::resolveBoxBoxCollision(Entity* boxA, Entity* boxB) {
    /**
     * @brief Simple physics: boxes push each other apart
     */
    float dx = boxA->position->x - boxB->position->x;
    float dy = boxA->position->y - boxB->position->y;
    
    /**
     * @brief Normalize direction
     */
    float distance = sqrt(dx * dx + dy * dy);
    if (distance > 0) {
        dx /= distance;
        dy /= distance;
        
        /**
         * @brief Push boxes apart
         * @details Half box size
         */
        float pushDistance = 16.0f;
        boxA->position->x += dx * pushDistance;
        boxA->position->y += dy * pushDistance;
        boxB->position->x -= dx * pushDistance;
        boxB->position->y -= dy * pushDistance;
        
        /**
         * @brief Update hitboxes
         */
        boxA->hitbox.x = boxA->position->x;
        boxA->hitbox.y = boxA->position->y;
        boxB->hitbox.x = boxB->position->x;
        boxB->hitbox.y = boxB->position->y;
    }
}

/**
 * @brief Resolve collision between a box and the checkpoint
 * @param box The box entity
 * @param checkpoint The checkpoint entity
 */
void KrishGame::resolveBoxCheckpointCollision(Entity* box, Entity* checkpoint) {
    /**
     * @brief Goal achievement - box reached the checkpoint!
     */
    std::cout << "🎉 Box reached the checkpoint! Score +100!" << std::endl;
    score += 100;
    std::cout << "Current score: " << score << std::endl;
    
    /**
     * @brief Optional: Remove the box or reset its position
     * @details For now, just log the achievement
     */
}

/**
 * @brief Spawn a new box entity
 */
void KrishGame::spawnBox() {
    /**
     * @brief Spawn first box on ground platform, subsequent boxes at random positions
     */
    float spawnX, spawnY;
    
    if (gameEntities.size() == 5) {
        /**
         * @brief First box - spawn on ground platform (after platforms + checkpoint)
         * @details Higher up on ground platform (platform is at y=500, box height ~32, so y=450 gives good clearance)
         */
        spawnX = 150.0f;
        spawnY = 450.0f;
    } else {
        /**
         * @brief Additional boxes - spawn at random positions
         * @details Upper area
         */
        spawnX = static_cast<float>(rand() % (Engine::getWindowWidth() - 100)) + 50;
        spawnY = static_cast<float>(rand() % 200) + 50;
    }
    
    Entity* box = entityManager.instantiateEntity(
        {spawnX, spawnY},
        {1.0f, 1.0f},
        boxTextureID,
        1
    );
    
    if (box) {
        box->physicsApplied = true;
        if (gameEntities.size() == 5) {
            /**
             * @brief First box - no initial velocity
             */
            box->velocity->direction = {0.0f, 0.0f};
        } else {
            /**
             * @brief Additional boxes - random velocity
             */
            box->velocity->direction = {
                static_cast<float>(rand() % 100 - 50),
                static_cast<float>(rand() % 50 + 25)
            };
        }
        gameEntities.push_back(box);
        std::cout << "Box spawned at (" << spawnX << ", " << spawnY << ") - Physics enabled" << std::endl;
    }
}

/**
 * @brief Create static platform entities
 */
void KrishGame::createStaticPlatforms() {
    /**
     * @brief Create ground platform using falling platform texture
     * @details Wide platform
     */
    Entity* ground = entityManager.instantiateEntity(
        {0.0f, 500.0f},
        {20.0f, 1.0f},
        platformTextureID,
        1
    );
    
    if (ground) {
        ground->physicsApplied = false;
        gameEntities.push_back(ground);
        std::cout << "Ground platform created!" << std::endl;
    }
    
    /**
     * @brief Create floating platform
     */
    Entity* floating = entityManager.instantiateEntity(
        {300.0f, 400.0f},
        {3.0f, 1.0f},
        platformTextureID,
        1
    );
    
    if (floating) {
        floating->physicsApplied = false;
        gameEntities.push_back(floating);
        std::cout << "Floating platform created!" << std::endl;
    }
    
    /**
     * @brief Create additional static platform for more interesting level design
     * @details Positioned higher up
     */
    Entity* highPlatform = entityManager.instantiateEntity(
        {500.0f, 200.0f},
        {2.0f, 1.0f},
        platformTextureID,
        1
    );
    
    if (highPlatform) {
        highPlatform->physicsApplied = false;
        gameEntities.push_back(highPlatform);
        std::cout << "High platform created!" << std::endl;
    }
}

/**
 * @brief Create moving platform entity
 */
void KrishGame::createMovingPlatform() {
    Entity* movingPlatform = entityManager.instantiateEntity(
        platformPath[0],
        {2.0f, 1.0f},
        platformTextureID,
        1
    );
    
    if (movingPlatform) {
        movingPlatform->physicsApplied = false;
        gameEntities.push_back(movingPlatform);
        std::cout << "Moving platform created with complex path!" << std::endl;
    }
}

/**
 * @brief Update moving platform position along predefined path
 */
void KrishGame::updateMovingPlatform(float dtSeconds) {
    /**
     * @brief Find the moving platform (should be the 4th entity)
     */
    if (gameEntities.size() < 4) return;
    
    Entity* movingPlatform = gameEntities[3];
    if (!movingPlatform) return;
    
    /**
     * @brief Get current and next waypoints
     */
    OrderedPair currentWaypoint = platformPath[platformPathIndex];
    int nextIndex = (platformPathIndex + 1) % platformPath.size();
    OrderedPair nextWaypoint = platformPath[nextIndex];
    
    /**
     * @brief Calculate direction vector
     */
    float dx = nextWaypoint.x - currentWaypoint.x;
    float dy = nextWaypoint.y - currentWaypoint.y;
    float distance = sqrt(dx * dx + dy * dy);
    
    /**
     * @brief Normalize direction and apply speed
     */
    if (distance > 0) {
        float moveDistance = platformMoveSpeed * dtSeconds;
        platformPathProgress += moveDistance / distance;
        
        /**
         * @brief If we've reached the next waypoint, move to it
         */
        if (platformPathProgress >= 1.0f) {
            platformPathProgress = 0.0f;
            platformPathIndex = nextIndex;
            movingPlatform->position->x = nextWaypoint.x;
            movingPlatform->position->y = nextWaypoint.y;
        } else {
            /**
             * @brief Interpolate between waypoints
             */
            movingPlatform->position->x = currentWaypoint.x + dx * platformPathProgress;
            movingPlatform->position->y = currentWaypoint.y + dy * platformPathProgress;
        }
    }
}

/**
 * @brief Reset the game state
 */
void KrishGame::resetGame() {
    /**
     * @brief Clear boxes (just remove from our list, engine will handle cleanup)
     * @details Keep platforms (0-3) and checkpoint (4)
     */
    if (gameEntities.size() > 5) {
        gameEntities.erase(gameEntities.begin() + 5, gameEntities.end() - 1);
    }
    
    /**
     * @brief Reset game state
     */
    playerAlive = true;
    if (lives <= 0) {
        lives = 3;
        score = 0;
    }
    
    std::cout << "Game reset! Lives: " << lives << std::endl;
}
