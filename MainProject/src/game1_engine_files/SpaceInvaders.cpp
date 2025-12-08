// this file was restructred from a file that had extensive AI assistance

#include "SpaceInvaders.h"
#include "../JobSystem.h"
#include "../Engine.h"
#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif
#include "../debug_system.h"
#include "../game1_game_files/PlayerController.h"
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


void SpaceInvaders::firstWord(Engine* engine) {
    this->engine = engine;
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 0, 255}); // Blue background
    config.setWindowSize({tileSize*(cols - 2), tileSize*(rows - 2)});
    clientId_ = generateClientId();
    grid.resize(rows, std::vector<Tile>(cols));
}

int SpaceInvaders::init() {
    voidTextureID = entityManager.loadTexture(windowManager.getRenderer(),
                                                "../media/void.png", 1);
    playerTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/ship.png", 1);

    enemy1TextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/circle.png", 1);
    enemy2TextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/square.png", 1);
    enemy3TextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/triangle.png", 1);

    bulletTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/bullet.png", 1);

    winTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/win.png", 1);

    loseTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/lose.png", 1);

    // none = 0
    // void = 1
    for (auto& col : grid)
        for (auto& tile : col) {
            tile = Tile();
            tile.type = 0;
        }

    SetRow(grid, 0, 1);
    SetColumn(grid, 0, 1);
    SetRow(grid , grid.size() - 1, 1);
    SetColumn(grid, grid[0].size() - 1, 1);

    if (voidTextureID == -1 || playerTextureID == -1 || iceTextureID == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }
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
                {(c * tileSize - (float)tileSize/2), r * tileSize - (float)tileSize/2},   // X = column * tileSize, Y = row * tileSize
                {1.0f, 1.0f},
                voidTextureID,
                clientId_
            );

            tile.entity->setPhysicsApplied(false);
            tile.entity->setGravityApplied(false);
            collidies.push_back(tile.entity);
        }
    }

    // Check if we are in replay mode
    // If we are, then skip creating the player
    // if (inReplayMode_) return 0;

    // the player entity
    player = entityManager.createEntity(
        {(float)config.getWindowSize().x/2, (float)tileSize/2 + tileSize * 15},
        {2.0f, 2.0f},playerTextureID, clientId_
    );

    myLocalId_ = player->entityID;
    if (player) {
        auto *pDataplayer = player->getComponent<PhysicsData>();
        player->getComponent<GraphicsData>()->currentFrame = 0;
        pDataplayer->physicsApplied = true;
        pDataplayer->gravityApplied = false;
        pDataplayer->velocity.direction = {0.0f, 0.0f};
        player->setName("player");
    }
    collidables.push_back(player);
    int rowTextures[] = {enemy1TextureID, enemy2TextureID, enemy3TextureID};

    for (int i = 0; i < rows_of_enemies; ++i)
    {
        std::vector<Entity*> newRow;
        int currentTexture = rowTextures[2-i];

        for (int j = 0; j < enemies_per_row; j++)
        {
            newRow.push_back(entityManager.createEntity(
                {(float)tileSize * 2 + j * tileSize, i * tileSize + (float)tileSize * 1.5f},
                {.8f,.8f},
                currentTexture,
                clientId_
            ));
            newRow[j]->setName("enemy");
            collidies.push_back(newRow[j]);
        }
        enemies.push_back(newRow);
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

void SpaceInvaders::update(float dtSeconds) {
    // currentTime = std::chrono::steady_clock::now();
    // deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;

    // Update component systems
    // ComponentSystemManager::update(dtSeconds);

    std::vector<Entity*> activeEntities = entityManager.getActiveEntities();

    // gravity is applied once per frame in Engine; do not reapply here

    std::vector<Pair> contacts;
    //std::mutex contactMutex;

    moveEnemies(dtSeconds);
    fireEnemies();

    contacts.clear();
        //std::vector<Job> detectJobs;
        for (Entity *A: collidables) {
            for (Entity *B: collidies) {
                if (!A->getComponent<PhysicsData>()->physicsApplied && !B->getComponent<PhysicsData>()->physicsApplied)
                    continue; //change to return for job system
                if (A->UUID == B->UUID)
                    continue;
                //bullet on bullet
                if ((A->name().length() == 11 && B->name().length() == 12) || (B->name().length() == 11 && A->name().length() == 12))
                    continue;
                //player bullet on enemy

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
    bool lose = false;
    for (auto &c: contacts) {
        if (c.A->name().length() == 12 && c.B->name().length() == 5) {
            c.A->getComponent<PhysicsData>()->vertices.clear();
            c.A->getComponent<PhysicsData>()->verticesStable.clear();
            c.B->getComponent<PhysicsData>()->vertices.clear();
            c.B->getComponent<PhysicsData>()->verticesStable.clear();
            c.A->setPhysicsApplied(false);
            c.B->setPhysicsApplied(false);
            entityManager.destroyEntity(c.B);
            entityManager.destroyEntity(c.A);
            for (auto& b : bullets) {
                if (b.entity == c.A) {
                    b.entity = nullptr;
                    break;
                }
            }
            for (auto& row : enemies) {
                for (auto& e : row) {
                    if (e && e->entityID == c.B->entityID) {
                        e = nullptr;
                        break;
                    }
                }
            }

            killCount++;
            if (killCount == 33) {
                Entity* win = entityManager.createEntity(
                    {rows/2.6f * tileSize, cols/2 * tileSize}, {.8, .8}, winTextureID, clientId_
                );
                win->setPhysicsApplied(false);
                win->setGravityApplied(false);
                win->getComponent<PhysicsData>()->vertices.clear();
                win->getComponent<PhysicsData>()->verticesStable.clear();
            }
            break;
        }
        if (c.A->name().length() == 6 && c.B->name().length() == 11) {
            c.A->getComponent<PhysicsData>()->vertices.clear();
            c.A->getComponent<PhysicsData>()->verticesStable.clear();
            c.B->getComponent<PhysicsData>()->vertices.clear();
            c.B->getComponent<PhysicsData>()->verticesStable.clear();
            c.A->setPhysicsApplied(false);
            c.B->setPhysicsApplied(false);
            entityManager.destroyEntity(c.B);
            c.A->getComponent<GraphicsData>()->textureID = voidTextureID;
            for (auto& b : bullets) {
                if (b.entity == c.B) {
                    b.entity = nullptr;
                    break;
                }
            }
            lose = true;
            break;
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
        event.setUUID("UUID", c.A->UUID);
        engine->eventManager.queue(event);
    }
        //engine->jobSystem().runJobs(collisionJobs);

    for (auto& bullet : bullets) {
        bullet.lifeTime += dtSeconds;
        if (bullet.lifeTime >= 1.0f && bullet.entity) {
             entityManager.destroyEntity(bullet.entity);
            bullet.entity = nullptr;   // mark for deletion
        }
    }

    bullets.erase(
        std::remove_if(
            bullets.begin(),
            bullets.end(),
            [](const Bullet& b){ return b.entity == nullptr; }
        ),
        bullets.end()
    );

    collidables.erase(
        std::remove_if(
            collidables.begin(),
            collidables.end(),
            [this](Entity* e){ return !entityManager.entityPool_.isValid(e->entityID); }
        ),
        collidables.end()
    );
    collidies.erase(
        std::remove_if(
            collidies.begin(),
            collidies.end(),
            [this](Entity* e){ return !entityManager.entityPool_.isValid(e->entityID); }
        ),
        collidies.end()
    );
    if (fireWait > 0)
        fireWait -= dtSeconds;
    if (fireWait < 0)
        fireWait = 0;
    lastTime = currentTime;
    dtCounter += dtSeconds;
    if (lose) {
        Entity* lose = entityManager.createEntity(
            {rows/2.6f * tileSize, cols/2 * tileSize}, {.8, .8}, loseTextureID, clientId_
        );
        lose->setPhysicsApplied(false);
        lose->setGravityApplied(false);
        lose->getComponent<PhysicsData>()->vertices.clear();
        lose->getComponent<PhysicsData>()->verticesStable.clear();
        fireDelay = 999999;
    }

}

void SpaceInvaders::fixedUpdate(float dtSeconds) {}

void SpaceInvaders::render() {}

void SpaceInvaders::end() {
    Event event(EventTypes::NETWORKED_DESTROY);
    event.setUUID("UUID", player->UUID);
    engine->eventManager.raise(event); //intentional raise to ensure destruction.

    // // Shutdown component system
    // ComponentSystemManager::shutdown();
    // std::cout << "Component system shutdown for networked game" << std::endl;
}

void SpaceInvaders::SetRow(std::vector<std::vector<Tile>>& grid, int row, int type)
{
    for (auto& tile : grid[row]) {
        tile.type = type;
    }
}

void SpaceInvaders::SetColumn(std::vector<std::vector<Tile>>& grid, int col, int type)
{
    for (auto& tile : grid) {
        tile[col].type = type;
    }
}

void SpaceInvaders::moveEnemies(float dt) {
    FloatPair* pos;
    for (int i = 0; i < rows_of_enemies; ++i)
    {
        for (int j = 0; j < enemies_per_row; j++)
        {
            if (enemies[i][j] == nullptr)
                continue;
            pos = &enemies[i][j]->getComponent<PhysicsData>()->position;
            if (enemyMoveRight) {
                if (pos->x > tileSize * 13.5) {
                    enemyMoveRight = false;
                    moveSpeed += 2.0f;
                    shiftEnemiesDown();
                }
                else
                    pos->x += moveSpeed * dt;
            } else {
                if (pos->x < tileSize/2) {
                    enemyMoveRight = true;
                    moveSpeed += 2.0f;
                    shiftEnemiesDown();
                }
                else
                    pos->x -= moveSpeed * dt;
            }
        }
    }
}

void SpaceInvaders::shiftEnemiesDown() {
    for (int i = 0; i < rows_of_enemies; ++i)
        for (int j = 0; j < enemies_per_row; j++)
            if (enemies[i][j] != nullptr)
                enemies[i][j]->getComponent<PhysicsData>()->position.y += tileSize * 0.5f;
}

void SpaceInvaders::fireEnemies() {
    for (int i = 0; i < rows_of_enemies; ++i)
        for (int j = 0; j < enemies_per_row; j++) {
            if (enemies[i][j] != nullptr && chanceCalculator(rows_of_enemies - i,   10000)) {
                Entity* bullet = entityManager.createEntity(
                    enemies[i][j]->getComponent<PhysicsData>()->position, {1, 1}, bulletTextureID, clientId_
                );
                bullet->setPhysicsApplied(true);
                bullet->setGravityApplied(false);
                bullet->getComponent<PhysicsData>()->velocity.direction = {0.0f, 500.0f};
                bullet->setName("enemyBullet");
                collidies.push_back(bullet);
                bullets.push_back({bullet, 0});
            }
        }
}

bool SpaceInvaders::chanceCalculator(int numerator, int denominator)
{
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(1, denominator);
    return dist(rng) <= numerator;
}