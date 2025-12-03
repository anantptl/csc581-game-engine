// this file was restructred from a file that had extensive AI assistance

#include "NetworkedGame.h"
#include "Engine.h"
#include "JobSystem.h"
#include <chrono>
#include <iostream>
#include <random>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <unordered_set>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif
#include "Client_Files/network_manager.h"
// #include "../Legacy_Code/ComponentSystems.hpp"
// #include "../Legacy_Code/EntityComponentBridge.hpp"
#include "EventEngineDelegates/ClientNetworkEvents.h"
#include "EventSystem/Event.h"
#include "EventSystem/EventTypes.h"
#include "Server_GameClient_Code/ReplayManager.h"
#include "Server_GameClient_Code/serialize.h"
#include "debug_system.h"
#include "physics.h"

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
    config.setGravityWeight(800); // pixels per second squared - stronger gravity for Plinko
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({20, 20, 40, 255}); // Dark background for Plinko
    clientId_ = generateClientId();
    // client_main.cpp (inside NetworkedGame::firstWord after you set clientId_)

    // Check if we are in the replay mode
    // If so, then we don't need to worry about networking
    if (inReplayMode_)
        return;

    if (!networkManager_.initializeClient("localhost", 5555, 5556, clientId_)) {
        // (optional) try alt ports with the same clientId_
        if (!networkManager_.initializeClient("localhost", 5557, 5558,
                                              clientId_)) {
            std::cerr << "Failed to initialize network\n";
            networkConnected_ = false;
            return;
        }
    }

    // IMPORTANT: start the client thread once
    networkManager_.runClient();

    clientNetworkedEvents = new ClientNetworkEvents();
    clientNetworkedEvents->networkManager = &networkManager_;

    std::cout << "Connected to server as client ID: " << clientId_ << std::endl;
}

int NetworkedGame::init() {
    // Note: No peg texture needed - using fruits as platforms instead
    
    // Load fruit textures
    fruitTextureIDs_.clear();
    std::vector<std::string> fruitFiles = {
        "Apple.png", "Bananas.png", "Cherries.png", "Kiwi.png",
        "Melon.png", "Orange.png", "Pineapple.png", "Strawberry.png"
    };
    
    // Load fruit textures - check frame counts for each fruit
    // Apple: 17 frames, others need to be checked but using 1 as default
    // Melon and Orange are "evil" fruits
    std::vector<int> fruitFrames = {17, 1, 1, 1, 1, 1, 1, 1}; // Apple has 17 frames
    
    for (size_t i = 0; i < fruitFiles.size(); i++) {
        std::string path = "../media/Items/Fruits/" + fruitFiles[i];
        int textureID = entityManager.loadTexture(windowManager.getRenderer(),
                                                   path.c_str(), fruitFrames[i]);
        if (textureID != -1) {
            fruitTextureIDs_.push_back(textureID);
            std::cout << "Loaded fruit texture: " << fruitFiles[i] 
                      << " with " << fruitFrames[i] << " frames" << std::endl;
        } else {
            std::cerr << "Failed to load fruit texture: " << path << std::endl;
        }
    }
    
    if (fruitTextureIDs_.empty()) {
        std::cerr << "Failed to load fruit textures." << std::endl;
        return 1;
    }

    // Initialize camera manager (needed for rendering even in replay mode)
    g_CameraManager = new CameraManager(windowManager.getWindowWidth(),
                                        windowManager.getWindowHeight());

    // Check if we are in replay mode
    if (inReplayMode_)
        return 0;

    // Create fruit platforms (replacing brick platforms like in KrishGame)
    if (!networkConnected_ && !inReplayMode_) {
        collectibleFruits_.clear();
        
        // Get fruit texture for positioning (like brick texture in KrishGame)
        Texture *fruitTexture = entityManager.getTexture(fruitTextureIDs_[0]);
        if (!fruitTexture) {
            std::cerr << "Failed to get fruit texture for platform creation" << std::endl;
        } else {
            // Create fruit platforms like brick platforms in KrishGame
            // Use random fruits for variety
            std::vector<int> fruitIndices = {1, 2, 3, 6, 7}; // Bananas, Cherries, Kiwi, Pineapple, Strawberry
            std::srand(std::time(nullptr));
            
            for (int i = 0; i < 5; i++) {
                FloatPair platformScaling = {5.0f, 5.0f}; // Same as brick platforms
                FloatPair platformPosition = {
                    i * fruitTexture->dstRect.w * platformScaling.x,
                    windowManager.getWindowHeight() / 2 -
                        (fruitTexture->dstRect.h * platformScaling.y) + 20.0f};
                
                // Choose random fruit
                int fruitIndex = fruitIndices[rand() % fruitIndices.size()];
                int fruitTextureID = fruitTextureIDs_[fruitIndex];
                
                Entity *platform = entityManager.createEntity(
                    {platformPosition.x, platformPosition.y}, platformScaling,
                    fruitTextureID);
                
                if (platform) {
                    platform->setPhysicsApplied(false);
                    platform->localOnly = true;
                    collectibleFruits_.push_back(platform);
                }
            }
        }
        
        std::cout << "=== PLINKO GAME ===" << std::endl;
        std::cout << "Drop the apple and let it fall through the gaps!" << std::endl;
        std::cout << "Score is based on where it lands at the bottom." << std::endl;
        std::cout << "Controls: A/D to position, DOWN/SPACE to drop, W/Shift+W/Shift+W+Space to boost!" << std::endl;
    }
    
    // Spawn apple at the specified position (always spawn, regardless of network connection)
    if (!fruitTextureIDs_.empty() && !inReplayMode_) {
        float spawnX = 260.0f;
        float spawnY = 62.0f;
        
        // Use first fruit texture (Apple)
        int fruitTextureID = fruitTextureIDs_[0];
        
        Entity* ball = entityManager.createEntity(
            {spawnX, spawnY}, {2.5f, 2.5f}, fruitTextureID); // Increased size
        
        if (ball) {
            auto *pData = ball->getComponent<PhysicsData>();
            auto *gData = ball->getComponent<GraphicsData>();
            pData->physicsApplied = true;
            pData->gravityApplied = false; // Initially no gravity - held at top
            pData->velocity.direction.x = 0.0f;
            pData->velocity.direction.y = 0.0f;
            gData->currentFrame = 0;
            gData->textureID = fruitTextureID; // Ensure texture ID is set
            ball->localOnly = true;
            fruitBalls_.push_back(ball);
            appleBall_ = ball; // Set as the apple ball
            appleDropped_ = false; // Not dropped yet
            
            // Debug output
            std::cout << "Apple spawned at (" << spawnX << ", " << spawnY 
                      << ") with texture ID: " << fruitTextureID << std::endl;
        } else {
            std::cerr << "Failed to create apple entity!" << std::endl;
        }
    } else if (fruitTextureIDs_.empty()) {
        std::cerr << "No fruit textures loaded! Cannot spawn apple." << std::endl;
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;
    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    engine->eventManager.registerHandler({EventTypes::NETWORKED_SPAWN,
                                          EventTypes::NETWORKED_DESTROY,
                                          EventTypes::NETWORKED_UPDATE},
                                         clientNetworkedEvents);
    return 0;
}

void NetworkedGame::update(float dtSeconds) {
    // currentTime = std::chrono::steady_clock::now();
    // deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;

    // Check for 'R' key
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

    // Replay Logic - INACTIVE
    if (inReplayMode_) {

        static Uint32 lastSeek = 0;
        const Uint32 seekDebounceMs = 100; // Shorter debounce for seeking
        Uint32 nowMs = SDL_GetTicks();
        if (nowMs - lastSeek > seekDebounceMs) {
            if (engine->inputManager.keyPressed(
                    REWIND_REPLAY)) { // e.g., Left Arrow
                // Seeks back 5 seconds (300 frames @ 60hz)
                seekReplay(-300);
                lastSeek = nowMs;
            } else if (engine->inputManager.keyPressed(
                           FAST_FORWARD_REPLAY)) { // e.g., Right Arrow
                // Seeks forward 5 seconds
                seekReplay(300);
                lastSeek = nowMs;
            }
        }

        // dtSeconds is scaled/paused by Engine.cpp
        replayTimeAccumulator_ += dtSeconds;

        // SERVER_TICK_RATE should match your server's fixed update rate
        // (e.g., 60 FPS = 1.0f / 60.0f)
        const float SERVER_TICK_RATE = 1.0f / 120.0f;

        while (replayTimeAccumulator_ >= SERVER_TICK_RATE) {
            ServerState nextState;
            if (replayManager_.getNextFrame(nextState)) {
                // We have a frame, apply it
                printDeserializedState(nextState);
                applyServerState(nextState);
            } else {
                // Replay is over. You could pause or signal the engine to stop.
                replayTimeAccumulator_ = 0; // Stop processing
                // Example: gameTimeline_.togglePause(); // If you pass timeline
                // in
                break;
            }
            replayTimeAccumulator_ -= SERVER_TICK_RATE;
        }
    }

    else {
        std::vector<Entity *> activeEntities =
            entityManager.getActiveEntities();

        // Handle apple movement and dropping (similar to cat in KrishGame)
        if (appleBall_ && !inReplayMode_) {
            auto *pData = appleBall_->getComponent<PhysicsData>();
            if (pData) {
                float moveSpeed = 200.0f; // Movement speed in pixels per second
                
                // If not dropped yet, allow horizontal movement to position the apple
                if (!appleDropped_) {
                    // Keep apple at spawn position (prevent vertical movement)
                    pData->position.y = 62.0f;
                    pData->velocity.direction.y = 0.0f;
                    
                    // Handle horizontal movement (A/D or Left/Right keys)
                    if (engine->inputManager.keyPressed(LEFT)) {
                        pData->velocity.direction.x = -moveSpeed;
                    } else if (engine->inputManager.keyPressed(RIGHT)) {
                        pData->velocity.direction.x = moveSpeed;
                    } else {
                        pData->velocity.direction.x = 0.0f;
                    }
                    
                    // Drop the apple when DOWN key or SPACE is pressed
                    if (engine->inputManager.keyPressed(DOWN) || 
                        engine->inputManager.keyPressed(SPACE)) {
                        appleDropped_ = true;
                        pData->gravityApplied = true; // Enable gravity to drop
                        pData->velocity.direction.x = 0.0f; // Reset horizontal velocity when dropping
                    }
                } else {
                    // Once dropped, handle boost controls (same as KrishGame)
                    // Handle horizontal movement (A/D or Left/Right keys)
                    if (engine->inputManager.keyPressed(LEFT)) {
                        pData->velocity.direction.x = -moveSpeed;
                    } else if (engine->inputManager.keyPressed(RIGHT)) {
                        pData->velocity.direction.x = moveSpeed;
                    }
                    
                    // Handle vertical boost controls (W, BOOST, ULTRA_BOOST)
                    if (engine->inputManager.keyPressed(ULTRA_BOOST)) {
                        pData->velocity.direction.y = -moveSpeed * 4.0f; // 4x speed upward
                    } else if (engine->inputManager.keyPressed(BOOST)) {
                        pData->velocity.direction.y = -moveSpeed * 2.0f; // 2x speed upward
                    } else if (engine->inputManager.keyPressed(UP)) {
                        pData->velocity.direction.y = -moveSpeed; // Normal upward movement
                    }
                    
                    // Handle DOWN key (move down)
                    if (engine->inputManager.keyPressed(DOWN)) {
                        pData->velocity.direction.y = moveSpeed;
                    }
                }
            }
        }

        // Check if apple has fallen through the final gap (game over condition)
        if (appleBall_ && appleDropped_ && !inReplayMode_ && !gameOver_) {
            auto *pData = appleBall_->getComponent<PhysicsData>();
            int windowHeight = windowManager.getWindowHeight();
            int windowWidth = windowManager.getWindowWidth();
            
            // Game ends when apple falls through the bottom gap
            if (pData && pData->position.y > windowHeight + 50) {
                gameOver_ = true;
                
                // Calculate score based on where the apple landed (X position)
                // Like Plinko slots - different positions give different scores
                float normalizedX = pData->position.x / windowWidth;
                
                // 5 scoring slots: 10, 25, 50, 25, 10 points (center is highest)
                if (normalizedX < 0.2f) {
                    score_ = 10; // Far left
                } else if (normalizedX < 0.4f) {
                    score_ = 25; // Left-center
                } else if (normalizedX < 0.6f) {
                    score_ = 50; // Center (hardest to hit, highest points)
                } else if (normalizedX < 0.8f) {
                    score_ = 25; // Right-center
                } else {
                    score_ = 10; // Far right
                }
                
                // Output score to terminal
                if (!scoreOutputted_) {
                    std::cout << "\n========================================" << std::endl;
                    std::cout << "         GAME OVER - PLINKO!" << std::endl;
                    std::cout << "========================================" << std::endl;
                    std::cout << "Apple landed at X position: " << (int)pData->position.x << std::endl;
                    std::cout << "Final Score: " << score_ << " points" << std::endl;
                    std::cout << "========================================\n" << std::endl;
                    scoreOutputted_ = true;
                }
            }
        }

        // Clean up balls that have fallen off screen (but keep the apple ball)
        fruitBalls_.erase(
            std::remove_if(fruitBalls_.begin(), fruitBalls_.end(),
                [this](Entity* ball) {
                    if (!ball || ball == appleBall_) return false; // Don't remove apple ball
                    auto *pData = ball->getComponent<PhysicsData>();
                    if (pData && pData->position.y > windowManager.getWindowHeight() + 100) {
                        entityManager.destroyEntity(ball);
                        return true;
                    }
                    return false;
                }),
            fruitBalls_.end());

        // Collision detection
        std::vector<Pair> contacts;
        contacts.clear();

        for (Entity *A : activeEntities) {
            for (Entity *B : activeEntities) {
                if (A->UUID == B->UUID)
                    continue;

                if (!A || !B)
                    continue;
                
                // Skip collision between two static fruits (they're just visual)
                bool AIsFruit = std::find(collectibleFruits_.begin(), collectibleFruits_.end(), A) != collectibleFruits_.end();
                bool BIsFruit = std::find(collectibleFruits_.begin(), collectibleFruits_.end(), B) != collectibleFruits_.end();
                if (AIsFruit && BIsFruit)
                    continue; // Don't check collision between two fruits
                
                // Check collisions if at least one entity has physics applied, OR if one is the apple and other is a fruit
                bool AIsApple = (A == appleBall_);
                bool BIsApple = (B == appleBall_);
                bool shouldCheck = (A->getComponent<PhysicsData>()->physicsApplied || 
                                   B->getComponent<PhysicsData>()->physicsApplied) ||
                                   (AIsApple && BIsFruit) || (BIsApple && AIsFruit);
                
                if (!shouldCheck)
                    continue;

                CollisionInfo info = Physics::checkCollision(*A, *B);
                if (info.colliding) {
                    contacts.push_back({A, B, info});
                }
            }
        }

        // Collision handling - bounce balls off platforms and collect fruits
        for (auto &c : contacts) {
            if (!c.A->getComponent<PhysicsData>()->physicsApplied &&
                !c.B->getComponent<PhysicsData>()->physicsApplied)
                continue;
            
            // Determine which entity is the ball and which is a platform (fruit)
            Entity* ball = nullptr;
            Entity* platform = nullptr;
            
            bool AIsBall = std::find(fruitBalls_.begin(), fruitBalls_.end(), c.A) != fruitBalls_.end();
            bool BIsBall = std::find(fruitBalls_.begin(), fruitBalls_.end(), c.B) != fruitBalls_.end();
            bool AIsPlatform = std::find(collectibleFruits_.begin(), collectibleFruits_.end(), c.A) != collectibleFruits_.end();
            bool BIsPlatform = std::find(collectibleFruits_.begin(), collectibleFruits_.end(), c.B) != collectibleFruits_.end();
            
            if (AIsBall && BIsPlatform) {
                ball = c.A;
                platform = c.B;
            } else if (BIsBall && AIsPlatform) {
                ball = c.B;
                platform = c.A;
            }
            
            
            // Apply bounce physics to ball-platform collisions (fruits act as platforms)
            if (ball && platform) {
                auto *ballPData = ball->getComponent<PhysicsData>();
                if (ballPData) {
                    // Reflect velocity along the collision normal
                    SDL_FPoint normal = c.M.normal;
                    float dot = ballPData->velocity.direction.x * normal.x +
                               ballPData->velocity.direction.y * normal.y;
                    
                    // Apply bounce with some energy loss (damping)
                    float bounceDamping = 0.7f;
                    ballPData->velocity.direction.x -= 2.0f * dot * normal.x * bounceDamping;
                    ballPData->velocity.direction.y -= 2.0f * dot * normal.y * bounceDamping;
                    
                    // Add some randomness to make it more interesting
                    ballPData->velocity.direction.x += (rand() % 40 - 20) * 0.1f;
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

        // Network state updates
        ServerState serverState;
        if (networkManager_.receiveStateUpdate(serverState)) {
            if (replayManager_.isRecording())
                replayManager_.writeFrame(serverState);
            applyServerState(serverState);
        }
        
        // Update camera to show the Plinko board (fixed view)
        g_CameraManager->update(windowManager.getWindowWidth() / 2.0f,
                                windowManager.getWindowHeight() / 2.0f,
                                engine->gameTimeline().getDeltaTime());
    }
}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    // Clean up fruit balls
    for (auto* ball : fruitBalls_) {
        if (ball) {
            entityManager.destroyEntity(ball);
        }
    }
    fruitBalls_.clear();
    
    // Clean up collectible fruits
    for (auto* fruit : collectibleFruits_) {
        if (fruit) {
            entityManager.destroyEntity(fruit);
        }
    }
    collectibleFruits_.clear();
}

void NetworkedGame::applyServerState(const ServerState &state) {
    // discard older data that may have arrived late
    // In replay mode, we want to process all states regardless of timestamp
    if (!inReplayMode_ && state.timestamp <= lastStateUpdate_)
        return;

    // grab local list ONCE before the loop
    std::vector<Entity *> localEntities = entityManager.getActiveEntities();

    // iterate through all entities from server
    for (const NetStruct &ed : state.entities) {
        liveServerKeys.insert(ed.uuid);

        EntityID localId;
        Entity *entity = nullptr;

        // check if it exists on our local map, TODO: perhaps make a better
        // system later
        for (Entity *e : localEntities) {
            if (e->UUID == ed.uuid) {
                entity = e;
                break;
            }
        }

        // if it does not, create a local copy
        if (!entity) {
            // Map server texture IDs to client texture IDs
            int clientTextureID = fruitTextureIDs_[0]; // default to first fruit
            if (ed.textureId == 1) {
                clientTextureID = fruitTextureIDs_[0];
            } else if (ed.textureId >= 10 && ed.textureId < 10 + (int)fruitTextureIDs_.size()) {
                // Server uses texture IDs 10+ for fruits
                int fruitIndex = ed.textureId - 10;
                if (fruitIndex < (int)fruitTextureIDs_.size()) {
                    clientTextureID = fruitTextureIDs_[fruitIndex];
                }
            } else if (ed.textureId >= 0 && ed.textureId < (int)fruitTextureIDs_.size()) {
                // Direct fruit texture ID mapping
                clientTextureID = fruitTextureIDs_[ed.textureId];
            }

            // create a local replica and bind the mapping
            entity = entityManager.createEntity(
                ed.position, ed.scaling, clientTextureID,
                /*clientId*/ ed.ownerClientId,
                ed.uuid);
            continue;
        }

        auto *pData = entity->getComponent<PhysicsData>();
        // For all entities: use authoritative server transform
        pData->position.x = ed.position.x;
        pData->position.y = ed.position.y;
        pData->velocity.direction.x = ed.velocity.x;
        pData->velocity.direction.y = ed.velocity.y;
    }
    // Fetch fresh list for cleanup to include any newly created entities
    localEntities = entityManager.getActiveEntities();
    for (auto e : localEntities) {
        __uint128_t skey = e->UUID;
        // Don't destroy local-only entities (fruit platforms, local balls)
        if (liveServerKeys.find(skey) == liveServerKeys.end() && !e->localOnly)
            entityManager.destroyEntity(e);
    }
    liveServerKeys.clear();
    lastStateUpdate_ = state.timestamp;
}

bool NetworkedGame::initForReplay(const std::string &filename) {
    inReplayMode_ = true;
    networkConnected_ = false;

    // Load the replay file
    return replayManager_.loadReplay(filename);
}

void NetworkedGame::seekReplay(int frameDelta) {
    if (!inReplayMode_)
        return;

    int targetFrame = replayManager_.getCurrentFrame() + frameDelta;
    replayManager_.seek(targetFrame);

    // Clear accumulator
    replayTimeAccumulator_ = 0.0f;

    // Load and apply the frame we just seeked to
    ServerState seekedState;
    if (replayManager_.getNextFrame(seekedState)) {
        applyServerState(seekedState);
    }
}
