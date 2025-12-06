#include "NetworkedGame.h"
#include "Engine.h"
#include "JobSystem.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <random>
#include <unordered_set>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#endif
#include "Client_Files/network_manager.h"
#include "EventEngineDelegates/ClientNetworkEvents.h"
#include "EventSystem/Event.h"
#include "EventSystem/EventTypes.h"
#include "Server_GameClient_Code/ReplayManager.h"
#include "Server_GameClient_Code/serialize.h"
#include "debug_system.h"
#include "physics.h"
#include "Cient_Game_Files/PlayerController.h"

CameraManager *g_CameraManager = nullptr;

static uint32_t generateClientId() {
    std::random_device rd;
    uint64_t seed = (uint64_t)rd() ^
                    (uint64_t)std::chrono::high_resolution_clock::now()
                        .time_since_epoch()
                        .count()
#if defined(__linux__) || defined(__APPLE__)
                    ^ (uint64_t)getpid()
#endif
        ;
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<uint32_t> dist(1u, 0x7FFFFFFFu);
    return dist(rng);
}

void NetworkedGame::firstWord(Engine *engine) {
    this->engine = engine;
    config.setGravityWeight(800);
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({20, 20, 40, 255});
    clientId_ = generateClientId();

    if (inReplayMode_)
        return;

    if (!networkManager_.initializeClient("localhost", 5555, 5556, clientId_)) {
        if (!networkManager_.initializeClient("localhost", 5557, 5558,
                                              clientId_)) {
            std::cerr << "Failed to initialize network\n";
            networkConnected_ = false;
            return;
        }
    }

    networkManager_.runClient();

    clientNetworkedEvents = new ClientNetworkEvents();
    clientNetworkedEvents->networkManager = &networkManager_;

    std::cout << "Connected to server as client ID: " << clientId_ << std::endl;
}

int NetworkedGame::init() {
    fruitTextureIDs_.clear();
    std::vector<std::string> fruitFiles = {
        "Apple.png", "Bananas.png", "Cherries.png",  "Kiwi.png",
        "Melon.png", "Orange.png",  "Pineapple.png", "Strawberry.png"};

    // All fruits have 17 frames
    std::vector<int> fruitFrames = {17, 17, 17, 17, 17, 17, 17, 17};

    for (size_t i = 0; i < fruitFiles.size(); i++) {
        std::string path = "../media/Items/Fruits/" + fruitFiles[i];
        int textureID = entityManager.loadTexture(windowManager.getRenderer(),
                                                  path.c_str(), fruitFrames[i]);
        if (textureID != -1) {
            fruitTextureIDs_.push_back(textureID);
            std::cout << "Loaded fruit texture: " << fruitFiles[i] << " with "
                      << fruitFrames[i] << " frames" << std::endl;
        } else {
            std::cerr << "Failed to load fruit texture: " << path << std::endl;
        }
    }

    if (fruitTextureIDs_.empty()) {
        std::cerr << "Failed to load fruit textures." << std::endl;
        return 1;
    }

    // Load player character texture (Mask Dude Idle)
    std::string playerTexturePath = "../media/Main Characters/Mask Dude/Idle (32x32).png";
    playerTextureID_ = entityManager.loadTexture(windowManager.getRenderer(),
                                                 playerTexturePath.c_str(), 11);
    if (playerTextureID_ == -1) {
        std::cerr << "Failed to load player texture: " << playerTexturePath << std::endl;
        return 1;
    }
    std::cout << "Loaded player texture: " << playerTexturePath << " with 11 frames" << std::endl;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(),
                                        windowManager.getWindowHeight());

    if (inReplayMode_)
        return 0;

    // Create fruits regardless of network connection status for local gameplay
    if (!inReplayMode_) {
        collectibleFruits_.clear();

        // Create 5x5 grid of fruits matching server's grid layout
        const int windowWidth = windowManager.getWindowWidth();
        const float pegSpacingX = 80.0f;
        const float pegSpacingY = 80.0f;
        const int gridSize = 5;
        const float startX = windowWidth / 2.0f - (gridSize - 1) * pegSpacingX / 2.0f;
        const float startY = 150.0f;
        
        std::srand(std::time(nullptr));

        for (int row = 0; row < gridSize; row++) {
            for (int col = 0; col < gridSize; col++) {
                float fruitX = startX + col * pegSpacingX;
                float fruitY = startY + row * pegSpacingY;
                
                // Randomly select a fruit texture from all available fruits
                int fruitIndex = rand() % fruitTextureIDs_.size();
                int fruitTextureID = fruitTextureIDs_[fruitIndex];

                Entity *fruit = entityManager.createEntity(
                    {fruitX, fruitY}, {0.6f, 0.6f}, fruitTextureID);

                if (fruit) {
                    auto *gData = fruit->getComponent<GraphicsData>();
                    fruit->setPhysicsApplied(false);
                    fruit->setGravityApplied(false);
                    fruit->localOnly = true;
                    if (gData) {
                        gData->currentFrame = 0;  // Start at first frame
                    }
                    // CRITICAL: Initialize collision vertices after entity creation
                    // This ensures the collision system knows where the fruit is
                    Physics::updateWorldVertices(*fruit);
                    collectibleFruits_.push_back(fruit);
                }
            }
        }
    }

    if (playerTextureID_ != -1 && !inReplayMode_) {
        // Calculate position based on grid layout (matching server's 5x5 grid)
        const int windowWidth = windowManager.getWindowWidth();
        const float pegSpacingX = 80.0f;
        const float pegSpacingY = 80.0f;
        const int gridSize = 5;
        const float startX = windowWidth / 2.0f - (gridSize - 1) * pegSpacingX / 2.0f;
        const float startY = 150.0f;
        
        // Middle of last row (row 4, column 2)
        const float middleLastRowX = windowWidth / 2.0f;  // Center of grid
        const float middleLastRowY = startY + (gridSize - 1) * pegSpacingY;
        
        // Position 300 pixels below the middle of the last row
        const float spawnX = middleLastRowX;
        const float spawnY = middleLastRowY + 300.0f;

        Entity *ball = entityManager.createEntity({spawnX, spawnY},
                                                  {2.5f, 2.5f}, playerTextureID_);

        if (ball) {
            auto *pData = ball->getComponent<PhysicsData>();
            auto *gData = ball->getComponent<GraphicsData>();
            // Disable physics - player controls movement directly via position
            pData->physicsApplied = false;
            pData->gravityApplied = false;
            pData->velocity.direction.x = 0.0f;
            pData->velocity.direction.y = 0.0f;
            gData->currentFrame = 0;
            gData->textureID = playerTextureID_;
            ball->localOnly = true;
            // CRITICAL: Initialize collision vertices after player creation
            // This ensures collision detection uses the correct positions
            Physics::updateWorldVertices(*ball);
            fruitBalls_.push_back(ball);
            appleBall_ = ball;
            appleDropped_ = true;
        } else {
            std::cerr << "Failed to create player entity!" << std::endl;
        }
    } else if (playerTextureID_ == -1) {
        std::cerr << "Player texture not loaded! Cannot spawn player."
                  << std::endl;
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;
    lastScaleTime = 0;
    lastConstantScaleTime = 0;
    
    // Initialize bullet system
    bullets_.clear();
    bulletTrajectoryAngle_ = 0.0f; // Start pointing straight up
    bulletSpeed_ = 400.0f;
    lastBulletSpawnTime_ = std::chrono::steady_clock::now();

    engine->eventManager.registerHandler({EventTypes::NETWORKED_SPAWN,
                                          EventTypes::NETWORKED_DESTROY,
                                          EventTypes::NETWORKED_UPDATE},
                                         clientNetworkedEvents);

    // Set up player controller for the apple ball
    if (appleBall_ && !inReplayMode_) {
        playerController = new PlayerController();
        playerController->engine = engine;
        playerController->player = appleBall_;
        engine->eventManager.registerHandler(
            {EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED}, playerController);
    }

    return 0;
}

void NetworkedGame::update(float dtSeconds) {
    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;

    if (engine->inputManager.keyPressed(START_RECORDING) && !inReplayMode_ &&
        (SDL_GetTicks() - lastRecToggle > debounceMs)) {
        if (replayManager_.isRecording()) {
            replayManager_.stopRecording();
            INFO_LOG("NetworkedGame", "Stopped recording replay.");
        } else {
            replayManager_.startRecording("my_match.replay");
            INFO_LOG("NetworkedGame", "Started recording replay.");
        }
        lastRecToggle = SDL_GetTicks();
    }

    if (inReplayMode_) {
        static Uint32 lastSeek = 0;
        const Uint32 seekDebounceMs = 100;
        Uint32 nowMs = SDL_GetTicks();
        if (nowMs - lastSeek > seekDebounceMs) {
            if (engine->inputManager.keyPressed(REWIND_REPLAY)) {
                seekReplay(-300);
                lastSeek = nowMs;
            } else if (engine->inputManager.keyPressed(FAST_FORWARD_REPLAY)) {
                seekReplay(300);
                lastSeek = nowMs;
            }
        }

        replayTimeAccumulator_ += dtSeconds;
        const float SERVER_TICK_RATE = 1.0f / 120.0f;

        while (replayTimeAccumulator_ >= SERVER_TICK_RATE) {
            ServerState nextState;
            if (replayManager_.getNextFrame(nextState)) {
                printDeserializedState(nextState);
                applyServerState(nextState);
            } else {
                replayTimeAccumulator_ = 0;
                break;
            }
            replayTimeAccumulator_ -= SERVER_TICK_RATE;
        }
    }

    else {
        // Handle bullet trajectory adjustment and bullet spawning
        if (appleBall_ && !inReplayMode_ && !gameOver_) {
            auto *pData = appleBall_->getComponent<PhysicsData>();
            if (pData && !pData->physicsApplied) {
                // A/D keys adjust bullet trajectory instead of moving player
                const float trajectoryAdjustSpeed = 2.0f; // radians per second
                if (engine->inputManager.keyPressed(LEFT)) {
                    bulletTrajectoryAngle_ -= trajectoryAdjustSpeed * dtSeconds;
                }
                if (engine->inputManager.keyPressed(RIGHT)) {
                    bulletTrajectoryAngle_ += trajectoryAdjustSpeed * dtSeconds;
                }
                
                // Keep angle in reasonable range (optional, for visual feedback)
                // bulletTrajectoryAngle_ = std::fmod(bulletTrajectoryAngle_, 2.0f * M_PI);
                
                // Player movement disabled - player cannot move
                
                // Spawn bullet when SPACE is pressed (with debouncing)
                auto now = std::chrono::steady_clock::now();
                auto timeSinceLastSpawn = std::chrono::duration_cast<std::chrono::milliseconds>(
                    now - lastBulletSpawnTime_);
                
                if (engine->inputManager.keyPressed(SPACE) && 
                    timeSinceLastSpawn >= bulletSpawnDebounceDelay) {
                    // Spawn bullet from player position
                    if (pData) {
                        // Use first fruit texture as bullet (or could use a different texture)
                        int bulletTextureID = fruitTextureIDs_.empty() ? playerTextureID_ : fruitTextureIDs_[0];
                        
                        Entity *bullet = entityManager.createEntity(
                            {pData->position.x, pData->position.y}, 
                            {0.3f, 0.3f}, 
                            bulletTextureID);
                        
                        if (bullet) {
                            auto *bulletPData = bullet->getComponent<PhysicsData>();
                            auto *bulletGData = bullet->getComponent<GraphicsData>();
                            
                            if (bulletPData && bulletGData) {
                                // Set bullet properties
                                bullet->setPhysicsApplied(false);
                                bullet->setGravityApplied(false);
                                bullet->localOnly = true;
                                
                                // Calculate velocity based on trajectory angle
                                // 0 radians = straight up (-Y direction in screen coordinates)
                                // Normalize direction vector, then multiply by speed when moving
                                float dirX = std::sin(bulletTrajectoryAngle_);
                                float dirY = -std::cos(bulletTrajectoryAngle_);
                                // Normalize
                                float length = std::sqrt(dirX * dirX + dirY * dirY);
                                if (length > 0.0f) {
                                    dirX /= length;
                                    dirY /= length;
                                }
                                bulletPData->velocity.direction.x = dirX;
                                bulletPData->velocity.direction.y = dirY;
                                bulletPData->velocity.magnitude = bulletSpeed_;
                                
                                if (bulletGData) {
                                    bulletGData->currentFrame = 0;
                                }
                                
                                // CRITICAL: Initialize collision vertices after bullet creation
                                // This ensures collision detection uses the correct positions
                                Physics::updateWorldVertices(*bullet);
                                
                                bullets_.push_back(bullet);
                                lastBulletSpawnTime_ = now;
                            }
                        }
                    }
                }
            }
        }
        
        // Update bullets - move them in their trajectory direction
        if (!inReplayMode_ && !gameOver_) {
            int windowWidth = windowManager.getWindowWidth();
            int windowHeight = windowManager.getWindowHeight();
            
            bullets_.erase(
                std::remove_if(bullets_.begin(), bullets_.end(),
                    [this, windowWidth, windowHeight, dtSeconds](Entity *bullet) {
                        if (!bullet) return true;
                        
                        auto *pData = bullet->getComponent<PhysicsData>();
                        if (!pData) return true;
                        
                        // Move bullet based on velocity direction and speed
                        // Velocity direction is normalized, multiply by speed and dt
                        pData->position.x += pData->velocity.direction.x * bulletSpeed_ * dtSeconds;
                        pData->position.y += pData->velocity.direction.y * bulletSpeed_ * dtSeconds;
                        
                        // Update collision vertices
                        Physics::updateWorldVertices(*bullet);
                        
                        // Remove bullet if it goes off screen
                        if (pData->position.x < -50 || pData->position.x > windowWidth + 50 ||
                            pData->position.y < -50 || pData->position.y > windowHeight + 50) {
                            entityManager.destroyEntity(bullet);
                            return true;
                        }
                        return false;
                    }),
                bullets_.end());
        }

        // Move fruits down at a small rate
        if (!inReplayMode_ && !gameOver_) {
            const float fruitFallSpeed = 30.0f; // pixels per second
            int windowHeight = windowManager.getWindowHeight();
            
            // Get player position for comparison
            float playerY = 0.0f;
            if (appleBall_) {
                auto* playerPData = appleBall_->getComponent<PhysicsData>();
                if (playerPData) {
                    playerY = playerPData->position.y;
                }
            }
            
            for (Entity* fruit : collectibleFruits_) {
                if (!fruit) continue;
                
                auto* pData = fruit->getComponent<PhysicsData>();
                if (pData) {
                    // Move fruit down
                    pData->position.y += fruitFallSpeed * dtSeconds;
                    
                    // CRITICAL: Update collision vertices after moving
                    // This ensures collision detection uses the correct positions
                    Physics::updateWorldVertices(*fruit);
                    
                    // Check if fruit has come below the player
                    if (appleBall_ && pData->position.y > playerY) {
                        gameOver_ = true;
                        
                        if (!scoreOutputted_) {
                            int fruitsPopped = score_ / 10; // Each fruit is worth 10 points
                            std::cout << "\n========================================"
                                      << std::endl;
                            std::cout << "         GAME OVER - FRUIT SHOOTER!" << std::endl;
                            std::cout << "========================================"
                                      << std::endl;
                            std::cout << "A fruit came below you!" << std::endl;
                            std::cout << "Fruits popped: " << fruitsPopped << std::endl;
                            std::cout << "Final Score: " << score_ << " points"
                                      << std::endl;
                            std::cout << "========================================\n"
                                      << std::endl;
                            scoreOutputted_ = true;
                            // Post SDL quit event for graceful shutdown
                            SDL_Event quitEvent;
                            quitEvent.type = SDL_EVENT_QUIT;
                            SDL_PushEvent(&quitEvent);
                        }
                        break; // Exit loop once game over is triggered
                    }
                    
                    // Check if fruit's bottom edge has passed the window bottom
                    // Get fruit's scaled height
                    auto* gData = fruit->getComponent<GraphicsData>();
                    float fruitHeight = 32.0f; // Base texture height (default for fruit sprites)
                    if (gData) {
                        // Get actual texture height if available
                        if (gData->texture && gData->texture->srcRect.h > 0) {
                            fruitHeight = gData->texture->srcRect.h;
                        }
                        // Apply scaling
                        if (gData->scaling.y > 0) {
                            fruitHeight *= gData->scaling.y;
                        }
                    }
                    
                    // Check if fruit's bottom edge has passed the window bottom
                    if (pData->position.y + fruitHeight / 2.0f > windowHeight) {
                        gameOver_ = true;
                        
                        if (!scoreOutputted_) {
                            int fruitsPopped = score_ / 10; // Each fruit is worth 10 points
                            std::cout << "\n========================================"
                                      << std::endl;
                            std::cout << "         GAME OVER - FRUIT SHOOTER!" << std::endl;
                            std::cout << "========================================"
                                      << std::endl;
                            std::cout << "A fruit reached the bottom!" << std::endl;
                            std::cout << "Fruits popped: " << fruitsPopped << std::endl;
                            std::cout << "Final Score: " << score_ << " points"
                                      << std::endl;
                            std::cout << "========================================\n"
                                      << std::endl;
                            scoreOutputted_ = true;
                            // Post SDL quit event for graceful shutdown
                            SDL_Event quitEvent;
                            quitEvent.type = SDL_EVENT_QUIT;
                            SDL_PushEvent(&quitEvent);
                        }
                        break; // Exit loop once game over is triggered
                    }
                }
            }
        }

        std::vector<Entity *> activeEntities =
            entityManager.getActiveEntities();

        if (appleBall_ && appleDropped_ && !inReplayMode_ && !gameOver_) {
            auto *pData = appleBall_->getComponent<PhysicsData>();
            int windowHeight = windowManager.getWindowHeight();
            int windowWidth = windowManager.getWindowWidth();

            if (pData && pData->position.y > windowHeight + 50) {
                gameOver_ = true;

                float normalizedX = pData->position.x / windowWidth;
                float centerX = 0.5f;
                float distanceFromCenter = std::abs(normalizedX - centerX);
                float normalizedDistance = distanceFromCenter * 2.0f;
                const int minScore = 10;
                const int maxScore = 100;
                float scoreMultiplier = normalizedDistance * normalizedDistance;
                score_ = minScore + static_cast<int>(scoreMultiplier *
                                                     (maxScore - minScore));

                if (!scoreOutputted_) {
                    int fruitsPopped = score_ / 10; // Each fruit is worth 10 points
                    std::cout << "\n========================================"
                              << std::endl;
                    std::cout << "         GAME OVER - PLINKO!" << std::endl;
                    std::cout << "========================================"
                              << std::endl;
                    std::cout << "Apple landed at X position: "
                              << (int)pData->position.x << std::endl;
                    std::cout << "Fruits popped: " << fruitsPopped << std::endl;
                    std::cout << "Final Score: " << score_ << " points"
                              << std::endl;
                    std::cout << "========================================\n"
                              << std::endl;
                    scoreOutputted_ = true;
                    // Post SDL quit event for graceful shutdown
                    SDL_Event quitEvent;
                    quitEvent.type = SDL_EVENT_QUIT;
                    SDL_PushEvent(&quitEvent);
                }
            }
        }

        fruitBalls_.erase(
            std::remove_if(fruitBalls_.begin(), fruitBalls_.end(),
                           [this](Entity *ball) {
                               if (!ball || ball == appleBall_)
                                   return false;
                               auto *pData = ball->getComponent<PhysicsData>();
                               if (pData &&
                                   pData->position.y >
                                       windowManager.getWindowHeight() + 100) {
                                   entityManager.destroyEntity(ball);
                                   return true;
                               }
                               return false;
                           }),
            fruitBalls_.end());

        std::vector<Pair> contacts;

        for (Entity *A : activeEntities) {
            for (Entity *B : activeEntities) {
                if (A->UUID == B->UUID)
                    continue;

                if (!A || !B)
                    continue;

                auto *pDataA = A->getComponent<PhysicsData>();
                auto *pDataB = B->getComponent<PhysicsData>();
                
                // Skip if either entity doesn't have physics data
                if (!pDataA || !pDataB)
                    continue;

                bool AIsFruit = std::find(collectibleFruits_.begin(),
                                          collectibleFruits_.end(),
                                          A) != collectibleFruits_.end();
                bool BIsFruit = std::find(collectibleFruits_.begin(),
                                          collectibleFruits_.end(),
                                          B) != collectibleFruits_.end();
                if (AIsFruit && BIsFruit)
                    continue;

                bool AIsApple = (A == appleBall_);
                bool BIsApple = (B == appleBall_);
                bool AIsBullet = std::find(bullets_.begin(), bullets_.end(), A) != bullets_.end();
                bool BIsBullet = std::find(bullets_.begin(), bullets_.end(), B) != bullets_.end();
                bool shouldCheck =
                    (pDataA->physicsApplied || pDataB->physicsApplied) ||
                    (AIsApple && BIsFruit) || (BIsApple && AIsFruit) ||
                    (AIsBullet && BIsFruit) || (BIsBullet && AIsFruit);

                if (!shouldCheck)
                    continue;

                CollisionInfo info = Physics::checkCollision(*A, *B);
                if (info.colliding) {
                    contacts.push_back({A, B, info});
                }
            }
        }

        for (auto &c : contacts) {
            Entity *ball = nullptr;
            Entity *platform = nullptr;
            Entity *bullet = nullptr;
            Entity *fruit = nullptr;

            bool AIsBall = std::find(fruitBalls_.begin(), fruitBalls_.end(),
                                     c.A) != fruitBalls_.end();
            bool BIsBall = std::find(fruitBalls_.begin(), fruitBalls_.end(),
                                     c.B) != fruitBalls_.end();
            bool AIsBullet = std::find(bullets_.begin(), bullets_.end(),
                                       c.A) != bullets_.end();
            bool BIsBullet = std::find(bullets_.begin(), bullets_.end(),
                                       c.B) != bullets_.end();
            bool AIsPlatform =
                std::find(collectibleFruits_.begin(), collectibleFruits_.end(),
                          c.A) != collectibleFruits_.end();
            bool BIsPlatform =
                std::find(collectibleFruits_.begin(), collectibleFruits_.end(),
                          c.B) != collectibleFruits_.end();

            // Handle bullet-fruit collisions (destroy both)
            if (AIsBullet && BIsPlatform) {
                bullet = c.A;
                fruit = c.B;
            } else if (BIsBullet && AIsPlatform) {
                bullet = c.B;
                fruit = c.A;
            }
            
            if (bullet && fruit) {
                // Remove bullet and fruit from game
                entityManager.destroyEntity(bullet);
                bullets_.erase(std::remove(bullets_.begin(), bullets_.end(), bullet), bullets_.end());
                
                entityManager.destroyEntity(fruit);
                collectibleFruits_.erase(std::remove(collectibleFruits_.begin(), collectibleFruits_.end(), fruit), collectibleFruits_.end());
                
                // Increase score
                score_ += 10;
                
                // Check if all fruits are destroyed (win condition)
                if (collectibleFruits_.empty() && !gameOver_ && !scoreOutputted_) {
                    gameOver_ = true;
                    int fruitsPopped = score_ / 10; // Each fruit is worth 10 points
                    std::cout << "\n========================================"
                              << std::endl;
                    std::cout << "         YOU WIN - FRUIT SHOOTER!" << std::endl;
                    std::cout << "========================================"
                              << std::endl;
                    std::cout << "You destroyed all the fruits!" << std::endl;
                    std::cout << "Fruits popped: " << fruitsPopped << std::endl;
                    std::cout << "Final Score: " << score_ << " points"
                              << std::endl;
                    std::cout << "========================================\n"
                              << std::endl;
                    scoreOutputted_ = true;
                    // Post SDL quit event for graceful shutdown
                    SDL_Event quitEvent;
                    quitEvent.type = SDL_EVENT_QUIT;
                    SDL_PushEvent(&quitEvent);
                }
                
                continue; // Skip to next collision
            }

            // Handle ball-platform collisions (bounce)
            if (AIsBall && BIsPlatform) {
                ball = c.A;
                platform = c.B;
            } else if (BIsBall && AIsPlatform) {
                ball = c.B;
                platform = c.A;
            }

            if (ball && platform) {
                auto *ballPData = ball->getComponent<PhysicsData>();
                if (ballPData) {
                    SDL_FPoint normal = c.M.normal;
                    float dot = ballPData->velocity.direction.x * normal.x +
                                ballPData->velocity.direction.y * normal.y;

                    float bounceDamping = 0.7f;
                    ballPData->velocity.direction.x -=
                        2.0f * dot * normal.x * bounceDamping;
                    ballPData->velocity.direction.y -=
                        2.0f * dot * normal.y * bounceDamping;

                    ballPData->velocity.direction.x +=
                        (rand() % 40 - 20) * 0.1f;
                }
            }

            Event event(EventTypes::COLLISION);
            event.setEntity("EntityA", c.A);
            event.setEntity("EntityB", c.B);
            event.setBool("Colliding", c.M.colliding);
            event.setSDL_FPoint("Normal", c.M.normal);
            event.setFloat("Penetration", c.M.penetration);
            event.setInt("ContactCount", c.M.contactCount);
            event.setSDL_FPoint("ContactA", c.M.contacts[0]);
            event.setSDL_FPoint("ContactB", c.M.contacts[1]);
            engine->eventManager.queue(event);
        }

        lastTime = currentTime;

        ServerState serverState;
        if (networkManager_.receiveStateUpdate(serverState)) {
            if (replayManager_.isRecording())
                replayManager_.writeFrame(serverState);
            applyServerState(serverState);
        }

        if (appleBall_ && g_CameraManager) {
            auto *pData = appleBall_->getComponent<PhysicsData>();
            if (pData) {
                g_CameraManager->update(pData->position.x, pData->position.y,
                                        engine->gameTimeline().getDeltaTime());
            }
        }
    }
}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    // CRITICAL: Stop network manager threads before cleanup to prevent mutex errors
    // This ensures all threads are joined and mutexes are released properly
    if (networkConnected_ && !inReplayMode_) {
        networkManager_.stopClient();
    }

    for (auto *ball : fruitBalls_) {
        if (ball) {
            entityManager.destroyEntity(ball);
        }
    }
    fruitBalls_.clear();

    for (auto *fruit : collectibleFruits_) {
        if (fruit) {
            entityManager.destroyEntity(fruit);
        }
    }
    collectibleFruits_.clear();

    for (auto *bullet : bullets_) {
        if (bullet) {
            entityManager.destroyEntity(bullet);
        }
    }
    bullets_.clear();

    if (playerController) {
        delete playerController;
        playerController = nullptr;
    }

    if (clientNetworkedEvents) {
        delete clientNetworkedEvents;
        clientNetworkedEvents = nullptr;
    }
}

void NetworkedGame::applyServerState(const ServerState &state) {
    if (!inReplayMode_ && state.timestamp <= lastStateUpdate_)
        return;

    std::vector<Entity *> localEntities = entityManager.getActiveEntities();

    for (const NetStruct &ed : state.entities) {
        liveServerKeys.insert(ed.uuid);

        EntityID localId;
        Entity *entity = nullptr;

        for (Entity *e : localEntities) {
            if (e->UUID == ed.uuid) {
                entity = e;
                break;
            }
        }

        if (!entity) {
            int clientTextureID = fruitTextureIDs_[0];
            if (ed.textureId == 1) {
                clientTextureID = fruitTextureIDs_[0];
            } else if (ed.textureId >= 10 &&
                       ed.textureId < 10 + (int)fruitTextureIDs_.size()) {
                int fruitIndex = ed.textureId - 10;
                if (fruitIndex < (int)fruitTextureIDs_.size()) {
                    clientTextureID = fruitTextureIDs_[fruitIndex];
                }
            } else if (ed.textureId >= 0 &&
                       ed.textureId < (int)fruitTextureIDs_.size()) {
                clientTextureID = fruitTextureIDs_[ed.textureId];
            }

            entity = entityManager.createEntity(ed.position, ed.scaling,
                                                clientTextureID,
                                                ed.ownerClientId, ed.uuid);
            continue;
        }

        auto *pData = entity->getComponent<PhysicsData>();
        pData->position.x = ed.position.x;
        pData->position.y = ed.position.y;
        pData->velocity.direction.x = ed.velocity.x;
        pData->velocity.direction.y = ed.velocity.y;
    }
    localEntities = entityManager.getActiveEntities();
    for (auto e : localEntities) {
        __uint128_t skey = e->UUID;
        if (liveServerKeys.find(skey) == liveServerKeys.end() && !e->localOnly)
            entityManager.destroyEntity(e);
    }
    liveServerKeys.clear();
    lastStateUpdate_ = state.timestamp;
}

bool NetworkedGame::initForReplay(const std::string &filename) {
    inReplayMode_ = true;
    networkConnected_ = false;

    return replayManager_.loadReplay(filename);
}

void NetworkedGame::seekReplay(int frameDelta) {
    if (!inReplayMode_)
        return;

    int targetFrame = replayManager_.getCurrentFrame() + frameDelta;
    replayManager_.seek(targetFrame);

    replayTimeAccumulator_ = 0.0f;

    ServerState seekedState;
    if (replayManager_.getNextFrame(seekedState)) {
        applyServerState(seekedState);
    }
}
