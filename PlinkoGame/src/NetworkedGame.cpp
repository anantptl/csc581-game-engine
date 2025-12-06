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

    std::vector<int> fruitFrames = {17, 1, 1, 1, 1, 1, 1, 1};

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

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(),
                                        windowManager.getWindowHeight());

    if (inReplayMode_)
        return 0;

    if (!networkConnected_ && !inReplayMode_) {
        collectibleFruits_.clear();

        Texture *fruitTexture = entityManager.getTexture(fruitTextureIDs_[0]);
        if (!fruitTexture) {
            std::cerr << "Failed to get fruit texture for platform creation"
                      << std::endl;
        } else {
            std::vector<int> fruitIndices = {1, 2, 3, 6, 7};
            std::srand(std::time(nullptr));

            for (int i = 0; i < 5; i++) {
                FloatPair platformScaling = {5.0f, 5.0f};
                FloatPair platformPosition = {
                    i * fruitTexture->dstRect.w * platformScaling.x,
                    windowManager.getWindowHeight() / 2 -
                        (fruitTexture->dstRect.h * platformScaling.y) + 20.0f};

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
    }

    if (!fruitTextureIDs_.empty() && !inReplayMode_) {
        const int windowWidth = windowManager.getWindowWidth();
        const float pegSpacingX = 120.0f;
        const float startX = windowWidth / 2.0f;
        const int pegsInFirstRow = 3;
        const float rowStartX =
            startX - (pegsInFirstRow - 1) * pegSpacingX / 2.0f;
        const float spawnX = rowStartX + pegSpacingX / 2.0f;
        const float spawnY = 100.0f;

        int fruitTextureID = fruitTextureIDs_[0];

        Entity *ball = entityManager.createEntity({spawnX, spawnY},
                                                  {2.5f, 2.5f}, fruitTextureID);

        if (ball) {
            auto *pData = ball->getComponent<PhysicsData>();
            auto *gData = ball->getComponent<GraphicsData>();
            pData->physicsApplied = true;
            pData->gravityApplied = true;
            pData->velocity.direction.x = 0.0f;
            pData->velocity.direction.y = 0.0f;
            gData->currentFrame = 0;
            gData->textureID = fruitTextureID;
            ball->localOnly = true;
            fruitBalls_.push_back(ball);
            appleBall_ = ball;
            appleDropped_ = true;
        } else {
            std::cerr << "Failed to create apple entity!" << std::endl;
        }
    } else if (fruitTextureIDs_.empty()) {
        std::cerr << "No fruit textures loaded! Cannot spawn apple."
                  << std::endl;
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
        std::vector<Entity *> activeEntities =
            entityManager.getActiveEntities();

        if (appleBall_ && !inReplayMode_) {
            auto *pData = appleBall_->getComponent<PhysicsData>();
            if (pData) {
                const int windowWidth = windowManager.getWindowWidth();
                const float pegSpacingX = 120.0f;
                const float startX = windowWidth / 2.0f;
                const int pegsInLastRow = 9;
                const float rowStartX =
                    startX - (pegsInLastRow - 1) * pegSpacingX / 2.0f;
                const float ballPadding = 50.0f;
                const float leftBound = rowStartX - ballPadding;
                const float rightBound =
                    rowStartX + (pegsInLastRow - 1) * pegSpacingX + ballPadding;

                static float randomChangeTimer = 0.0f;
                static float randomChangeInterval = 0.15f;
                randomChangeTimer += dtSeconds;

                if (randomChangeTimer >= randomChangeInterval) {
                    randomChangeTimer = 0.0f;
                    randomChangeInterval = 0.1f + (rand() % 100) / 1000.0f;

                    int direction = (rand() % 2 == 0) ? -1 : 1;

                    if (pData->position.x < leftBound + 100.0f) {
                        direction = 1;
                    } else if (pData->position.x > rightBound - 100.0f) {
                        direction = -1;
                    }

                    float horizontalSpeed = 100.0f + (rand() % 150);
                    float newVelocityX = direction * horizontalSpeed;

                    const float minDt = 0.0001f;
                    float safeDt = std::max(dtSeconds, minDt);
                    float predictedX =
                        pData->position.x + newVelocityX * safeDt;

                    if (predictedX < leftBound) {
                        newVelocityX = (leftBound - pData->position.x) / safeDt;
                        newVelocityX = std::max(newVelocityX, 0.0f);
                    } else if (predictedX > rightBound) {
                        newVelocityX =
                            (rightBound - pData->position.x) / safeDt;
                        newVelocityX = std::min(newVelocityX, 0.0f);
                    }

                    pData->velocity.direction.x = newVelocityX;

                    if (rand() % 4 == 0) {
                        float downwardBoost = 30.0f + (rand() % 70);
                        pData->velocity.direction.y += downwardBoost;
                    }
                }

                if (pData->position.x < leftBound) {
                    pData->position.x = leftBound;
                    if (pData->velocity.direction.x < 0.0f) {
                        pData->velocity.direction.x = 0.0f;
                    }
                } else if (pData->position.x > rightBound) {
                    pData->position.x = rightBound;
                    if (pData->velocity.direction.x > 0.0f) {
                        pData->velocity.direction.x = 0.0f;
                    }
                }
            }
        }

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
                    std::cout << "\n========================================"
                              << std::endl;
                    std::cout << "         GAME OVER - PLINKO!" << std::endl;
                    std::cout << "========================================"
                              << std::endl;
                    std::cout << "Apple landed at X position: "
                              << (int)pData->position.x << std::endl;
                    std::cout << "Final Score: " << score_ << " points"
                              << std::endl;
                    std::cout << "========================================\n"
                              << std::endl;
                    scoreOutputted_ = true;
                    std::exit(0);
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
                bool shouldCheck =
                    (A->getComponent<PhysicsData>()->physicsApplied ||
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

        for (auto &c : contacts) {
            if (!c.A->getComponent<PhysicsData>()->physicsApplied &&
                !c.B->getComponent<PhysicsData>()->physicsApplied)
                continue;

            Entity *ball = nullptr;
            Entity *platform = nullptr;

            bool AIsBall = std::find(fruitBalls_.begin(), fruitBalls_.end(),
                                     c.A) != fruitBalls_.end();
            bool BIsBall = std::find(fruitBalls_.begin(), fruitBalls_.end(),
                                     c.B) != fruitBalls_.end();
            bool AIsPlatform =
                std::find(collectibleFruits_.begin(), collectibleFruits_.end(),
                          c.A) != collectibleFruits_.end();
            bool BIsPlatform =
                std::find(collectibleFruits_.begin(), collectibleFruits_.end(),
                          c.B) != collectibleFruits_.end();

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
