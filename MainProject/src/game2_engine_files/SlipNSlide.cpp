// this file was restructred from a file that had extensive AI assistance

#include "SlipNSlide.h"
#include "../JobSystem.h"
#include "../Engine.h"
#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif
#include "../debug_system.h"
#include "../game2_game_files/PlayerController.h"
// #include "serialize.h"
#include "../EventSystem/EventTypes.h"

CameraManager* g_CameraManager = nullptr;

//generates UUID of client
static uint32_t generateClientId() {
    std::random_device rd;
    uint64_t seed = (uint64_t)rd() ^
                    (uint64_t)std::chrono::high_resolution_clock::now()
                        .time_since_epoch()
                        .count()
#if defined(__linux__) || defined(__APPLE__)
                    ^ (uint64_t)getpid();
#endif

    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<uint32_t> dist(1u, 0x7FFFFFFFu);
    return dist(rng);
}

static std::mt19937 rng(std::random_device{}());
static std::uniform_real_distribution<float> rainDistX(-2500.0f, 4000.0f);


void SlipNSlide::firstWord(Engine* engine) {
    this->engine = engine;
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    config.setWindowSize({20*cols, 20*rows});
    clientId_ = generateClientId();
    grid.resize(rows, std::vector<Tile>(cols));
}

int SlipNSlide::init() {
    stoneTextureID = entityManager.loadTexture(windowManager.getRenderer(),
                                                "../media/stone.png", 1);
    playerTextureID =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/player.png", 1);

    iceTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/ice.png", 1);

    winTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/win.png", 1);

    targetTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/target.png", 1);

    if (stoneTextureID == -1 || playerTextureID == -1 || iceTextureID == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    // ice = 0
    // stone = 1
    // win = 2
    for (auto& col : grid)
        for (auto& tile : col) {
            tile = Tile();
            tile.type = 0;
        }


    SetRow(grid, 0, 1);
    SetColumn(grid, 0, 1);
    SetRow(grid , grid.size() - 1, 1);
    SetColumn(grid, grid[0].size() - 1, 1);
    SetTile(grid, 24, 44, 2);
    SetTile(grid, 52, 27, 1);
    SetTile(grid, 50, 7, 1);
    SetTile(grid, 51, 7, 1);
    SetTile(grid, 52, 7, 1);
    SetTile(grid, 17, 26, 1);
    SetTile(grid, 18, 1, 1);
    SetTile(grid, 17, 2, 1);
    SetTile(grid, 23, 2, 1);
    SetTile(grid, 22, 1, 1);
    SetTile(grid, 22, 13, 1);
    SetTile(grid, 45, 12, 1);
    SetTile(grid, 45, 13, 1);
    SetTile(grid, 44, 1, 1);
    SetTile(grid, 44, 0, 1);

    SetTile(grid, 3, 1, 1);
    SetTile(grid, 4, 1, 1);
    SetTile(grid, 5, 1, 1);
    SetTile(grid, 6, 1, 1);
    SetTile(grid, 7, 1, 1);

    SetTile(grid, 2, 7, 1);
    SetTile(grid, 6, 43, 1);
    SetTile(grid, 7, 43, 1);
    SetTile(grid, 8, 43, 1);
    SetTile(grid, 9, 43, 1);
    SetTile(grid, 5, 35, 1);

    SetTile(grid, 35, 36, 1);
    SetTile(grid, 34, 20, 1);
    SetTile(grid, 18, 37, 1);
    SetTile(grid, 22, 21, 1);
    SetTile(grid, 8, 21, 1);
    SetTile(grid, 9, 21, 1);
    SetTile(grid, 10, 21, 1);

    int x = -1;
    int y = -1;
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            Tile& tile = grid[r][c];
            if (tile.type != 1)
                continue;

            tile.entity = entityManager.createEntity(
                {c * 20.0f + 10.0f, r * 20.0f + 10.0f},
                {1.0f, 1.0f},
                stoneTextureID,
                clientId_
            );

            tile.entity->setPhysicsApplied(false);
            tile.entity->setGravityApplied(false);
            collidies.push_back(tile.entity);
        }
    }

    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            Tile& tile = grid[r][c];
            if (tile.type != 0)
                continue;

            tile.entity = entityManager.createEntity(
                 {c * 20.0f + 10.0f, r * 20.0f + 10.0f},
                {1.0f, 1.0f},
                iceTextureID,
                clientId_
            );

            tile.entity->getComponent<PhysicsData>()->verticesStable.clear();
            tile.entity->getComponent<PhysicsData>()->vertices.clear();
            tile.entity->setPhysicsApplied(false);
            tile.entity->setGravityApplied(false);
        }
    }

    Tile& tile = grid[44][24];
    tile.entity = entityManager.createEntity({44 * 20 + 10, 24 * 20 + 10},{1, 1}, targetTextureID, clientId_);

    tile.entity->setPhysicsApplied(true);
    tile.entity->setGravityApplied(false);
    collidies.push_back(tile.entity);

    winTile = tile.entity;

    // Check if we are in replay mode
    // If we are, then skip creating the player
    // if (inReplayMode_) return 0;

    // the player entity
    player = entityManager.createEntity({43 * 20 + 10, 50 * 20 + 10}, {1.0f, 1.0f},
                                   playerTextureID, clientId_);

    player->setGravityApplied(false);

    myLocalId_ = player->entityID;
    if (player) {
        auto *pDataplayer = player->getComponent<PhysicsData>();
        player->getComponent<GraphicsData>()->currentFrame = 0;
        pDataplayer->physicsApplied = true;
        pDataplayer->gravityApplied = false;
        pDataplayer->velocity.direction = {0.0f, 0.0f};
        collidables.push_back(player);
        collidies.push_back(player);
    }


    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());
    playerController = new PlayerController();
    playerController->engine = engine;
    playerController->player = player;
    playerController->game = this;
    engine->eventManager.registerHandler({EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED, EventTypes::COLLISION}, playerController);

    // engine->eventManager.registerHandler({KeyID::START_RECORDING}, clientNetworkedEvents);
    // engine->eventManager.registerHandler({KeyID::STOP_RECORDING}, clientNetworkedEvents);
    return 0;
}

void SlipNSlide::update(float dtSeconds) {
    // currentTime = std::chrono::steady_clock::now();
    // deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;

    // Update component systems
    // ComponentSystemManager::update(dtSeconds);

    // gravity is applied once per frame in Engine; do not reapply here

    std::vector<Pair> contacts;
    //std::mutex contactMutex;

        contacts.clear();

    //std::vector<Job> detectJobs;
    for (Entity* A : collidables) {
        for (Entity* B : collidies) {
            if (!A->getComponent<PhysicsData>()->physicsApplied)
                continue;
            if (A->UUID == B->UUID)
                continue;

            //detectJobs.push_back([&, A, B]() {

            if (!A || !B)
                continue;//change to return for job system
            if (!A->getComponent<PhysicsData>()->physicsApplied && !B->getComponent<PhysicsData>()->physicsApplied)
                continue;//change to return for job system

            CollisionInfo info = Physics::checkCollision(*A, *B);
            if (info.colliding) {
                //std::lock_guard<std::mutex> lock(contactMutex);
                contacts.push_back({A, B, info});
            }
            //});
        }
    }
    //engine->jobSystem().runJobs(detectJobs);

    // collision handling - the resolution here dictates how smooth collisions
    // are handled

    //std::vector<Job> collisionJobs;
    for (auto &c : contacts) {
        Event event(EventTypes::COLLISION);
        event.setEntity("EntityA", c.A);
        event.setEntity("EntityB", c.B);
        event.setBool("Colliding", c.M.colliding);
        event.setSDL_FPoint("Normal", c.M.normal);
        event.setFloat("Penetration", c.M.penetration);
        event.setInt("ContactCount", c.M.contactCount);
        event.setSDL_FPoint("ContactA", c.M.contacts[0]);
        event.setSDL_FPoint("ContactB", c.M.contacts[1]);
        event.setUUID("UUID", c.A->UUID);
        engine->eventManager.queue(event);
        if (c.A->UUID == player->UUID && c.B->UUID == winTile->UUID)
            win = true;
        //});
    }
    if (win) {
        winText = entityManager.createEntity({450, 530}, {1, 1}, winTextureID, clientId_);
        winText->getComponent<PhysicsData>()->verticesStable.clear();
        winText->getComponent<PhysicsData>()->vertices.clear();
        winText->setPhysicsApplied(false);
        winText->setGravityApplied(false);
    }


    //engine->jobSystem().runJobs(collisionJobs);

    lastTime = currentTime;


    dtCounter += dtSeconds;
}

void SlipNSlide::fixedUpdate(float dtSeconds) {}

void SlipNSlide::render() {}

void SlipNSlide::end() {
    Event event(EventTypes::NETWORKED_DESTROY);
    event.setUUID("UUID", player->UUID);
    engine->eventManager.raise(event); //intentional raise to ensure destruction.

    // // Shutdown component system
    // ComponentSystemManager::shutdown();
    // std::cout << "Component system shutdown for networked game" << std::endl;
}

void SlipNSlide::SetRow(std::vector<std::vector<Tile>>& grid, int row, int type)
{
    for (auto& tile : grid[row]) {
        tile.type = type;
    }
}

void SlipNSlide::SetColumn(std::vector<std::vector<Tile>>& grid, int col, int type)
{
    for (auto& tile : grid) {
        tile[col].type = type;
    }
}

void SlipNSlide::SetTile(std::vector<std::vector<Tile>>& grid, int row, int col, int type)
{
    grid[row][col].type = type;
}
