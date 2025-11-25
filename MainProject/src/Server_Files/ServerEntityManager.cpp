// this file was restructred from a file that had minor AI assistance

#include "ServerEntityManager.h"
#include "../data_structs.h"
#include "../debug_system.h"
#include "../entity.h"
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <sstream>
#include "../EventSystem/EventTypes.h"
#include "../Server_GameClient_Code/Server_Object_Manager.h"

ServerEntityManager::ServerEntityManager()
    : frameCounter(0), entityPool_(10000), physicsPool_(10000), graphicsPool_(10000) {
    DEBUG_LOG("ServerEntityManager", "Constructor called");
}

ServerEntityManager::~ServerEntityManager() {
    DEBUG_LOG("ServerEntityManager", "Destructor called");
    destructionQueue_.clear();

    for (Texture *texture : textures) {
        if (texture && texture->texture) {
            SDL_DestroyTexture(texture->texture);
        }
        if (texture) {
            TRACK_DEALLOCATION("Texture", texture);
            delete texture;
        }
    }
    textures.clear();
    DEBUG_LOG("ServerEntityManager", "Destructor completed");
}

void ServerEntityManager::init(int entityCap, int textureCap, EventManager *eventManager) {
    DEBUG_LOG(
        "ServerEntityManager",
        "Initializing with entity capacity: " + std::to_string(entityCap) +
            ", texture capacity: " + std::to_string(textureCap));

    entityPool_ = EntityPool(entityCap);
    textures.reserve(textureCap);
    for (int i = 0; i < textureCap; i++) {
        textures.emplace_back(nullptr);
    }
    this->eventManager = eventManager;
    INFO_LOG("ServerEntityManager",
             "ServerEntityManager initialized with " +
                 std::to_string(entityCap) + " entity capacity and " +
                 std::to_string(textureCap) + " texture capacity");
}

Entity* ServerEntityManager::createEntity(FloatPair position, FloatPair scaling,
                                     int textureID, int clientId, __uint128_t id) {

    Entity* entity = createEntityHelper(position, scaling, textureID, clientId, id);

    entity->initializeVariables();
    Event event(EventTypes::SPAWN);
    event.setEntity("Entity", entity);
    event.setUUID("UUID", entity->UUID);
    eventManager->queue(event);
    return entity;
}

//polygons  TODO: implement
Entity* ServerEntityManager::createEntity(ShapeType shapeType, FloatPair position,
                                     FloatPair scaling, int textureID,
                                     float mass, float rotation,
                                     std::vector<SDL_FPoint> points, int clientId) {
    Entity* entity = createEntityHelper(position, scaling, textureID, clientId);

    entity->initializeVariables();

    return entity;
}

//circles TODO: implement
Entity* ServerEntityManager::createEntity(ShapeType shapeType, FloatPair position,
                                     FloatPair scaling, int textureID,
                                     float mass, float rotation, float radius, int clientId) {
    Entity* entity = createEntityHelper(position, scaling, textureID, clientId);

    entity->initializeVariables();

    return entity;
}

//ellipses TODO: implement
Entity* ServerEntityManager::createEntity(ShapeType shapeType, FloatPair position,
                                     FloatPair scaling, int textureID,
                                     float mass, float rotation, float width,
                                     float height, int clientId) {
    Entity* entity = createEntityHelper(position, scaling, textureID, clientId);

    entity->initializeVariables();

    return entity;
}

Entity* ServerEntityManager::createEntityHelper(FloatPair position,
                                           FloatPair scaling, int textureID, int clientId, __uint128_t id) {
    Entity* entity;
    if (id != 0)
        entity = entityPool_.createEntity(clientId, id);
    else
        entity = entityPool_.createEntity(clientId);
    if (!entity->entityID.isValid()) {
        std::cerr << "EntityManager: Failed to create entity in pool"
                  << std::endl;
        throw std::runtime_error("Failed to create entity in pool");
    }

    addComponent<PhysicsData>(*entity);
    addComponent<GraphicsData>(*entity);
    entity->initComponents();
    auto pData = entity->getComponent<PhysicsData>();
    auto gData = entity->getComponent<GraphicsData>();

    pData->position.x = position.x;
    pData->position.y = position.y;
    gData->scaling.x = scaling.x;
    gData->scaling.y = scaling.y;

    if (textureID >= 0 && textureID < textures.size()) {
        gData->textureID = textureID;
    } else if (textureID >= 0) {
        std::cerr << "EntityManager: Invalid textureID " << textureID
                  << " (texture count: " << textures.size() << ")" << std::endl;
    }

    std::cout << "EntityManager: Created entity with ID (index: " << entity->entityID.index
              << ", generation: " << entity->entityID.generation << ")" << std::endl;

    return entity;
}

/**
 * @brief Creates a new entity with scaled parameters based on current
 * window size
 * @param basePosition Base position to scale
 * @param baseScaling Base scaling to apply
 * @param textureID ID of texture to assign
 * @return EntityID of the newly created entity, or INVALID_ENTITY_ID if
 * creation failed
 */
Entity* createScaledEntity(FloatPair basePosition,
                            FloatPair baseScaling, int textureID,
                            int framesInTexture = 1);

bool ServerEntityManager::destroyEntityImmediate(Entity* entity) {

    DEBUG_LOG("EntityManager",
              "Destroying entity immediately with ID (index: " +
                  std::to_string(entity->entityID.index) +
                  ", generation: " + std::to_string(entity->entityID.generation) + ")");
    Event event(EventTypes::DEATH);
    event.setEntity("Entity", entity);
    event.setUUID("UUID", entity->UUID);
    eventManager->queue(event);
    physicsPool_.remove(entity->entityID);
    graphicsPool_.remove(entity->entityID);
    bool success = entityPool_.destroyEntity(entity);

    const EntityID* id = &entity->entityID;

    if (success) {
        INFO_LOG(
            "EntityManager",
            "Destroyed entity with ID (index: " + std::to_string(id->index) +
                ", generation: " + std::to_string(id->generation) + ")");
    } else {
        ERROR_LOG("EntityManager",
                  "Failed to destroy entity with ID (index: " +
                      std::to_string(id->index) +
                      ", generation: " + std::to_string(id->generation) + ")");
    }

    return success;
}

void ServerEntityManager::destroyEntity(Entity* entity) {
    DEBUG_LOG("EntityManager", "Scheduling entity destruction for ID (index: " +
                                   std::to_string(entity->entityID.index) + ", generation: " +
                                   std::to_string(entity->entityID.generation) + ")");
    physicsPool_.remove(entity->entityID);
    graphicsPool_.remove(entity->entityID);
    destructionQueue_.scheduleDestruction(entity);
}

Entity *ServerEntityManager::getEntity(EntityID id) const {
    // TRACK_MUTEX_LOCK("ServerEntityManager::accessMutex");
    std::lock_guard<std::mutex> lock(accessMutex);
    // TRACK_MUTEX_UNLOCK("ServerEntityManager::accessMutex");

    Entity *entity = entityPool_.getEntity(id);
    if (entity) {
        // TRACK_ENTITY_ACCESS("getEntity", entity);
    } else {
        DEBUG_LOG("ServerEntityManager",
                  "getEntity returned nullptr for ID (index: " +
                      std::to_string(id.index) +
                      ", generation: " + std::to_string(id.generation) + ")");
    }
    return entity;
}

Entity *ServerEntityManager::getEntityByUUID(__uint128_t uuid) const {
    std::lock_guard<std::mutex> lock(accessMutex);

    std::vector<Entity*> entities= entityPool_.getActiveEntities();
    for (Entity* entity : entities) {
        if (entity->UUID == uuid) {
            return entity;
        }
    }
    return nullptr;
}

bool ServerEntityManager::isValidEntity(EntityID id) const {
    return entityPool_.isValid(id);
}

void ServerEntityManager::processDestructions() {
    destructionQueue_.processDestructions(this->entityPool_);
}

std::vector<Entity*> ServerEntityManager::getActiveEntities() const {
    return entityPool_.getActiveEntities();
}

std::string ServerEntityManager::getPoolStats() const {
    std::ostringstream stats;
    stats << "EntityPool Stats:\n";
    stats << "  Active: " << entityPool_.getActiveCount() << "\n";
    stats << "  Free: " << entityPool_.getFreeCount() << "\n";
    stats << "  Max: " << entityPool_.getMaxEntities() << "\n";
    stats << "  Pending Destructions: " << destructionQueue_.getPendingCount()
          << "\n";
    return stats.str();
}

Texture *ServerEntityManager::getTexture(int textureID) {
    if (textureID >= 0 && textureID < textures.size()) {
        return textures[textureID];
    }
    return nullptr;
}

void ServerEntityManager::setEntityTexture(Entity *entity, int textureID) {
    auto pData = entity->getComponent<PhysicsData>();
    auto gData = entity->getComponent<GraphicsData>();
    Texture *texture = getTexture(textureID);
    if (texture && entity) {
        gData->texture = texture;
        gData->textureBox.w = texture->srcRect.w /
        gData->texture->framesInTexture *
        gData->scaling.x;
        gData->textureBox.h = texture->srcRect.h * gData->scaling.y;
        gData->textureBox.x = pData->position.x;
        gData->textureBox.y = pData->position.y;
    }
}

void ServerEntityManager::updateEntities(float deltaTime) {
    frameCounter++;

    //need reference to mod this
    std::unordered_map<int, float>* liveClients = &serverNetworkManager.getLiveClients();

    for (auto& [id, freshness] : *liveClients)
    {
        freshness += deltaTime;
    }


    //TODO: this should be made configurable
    float timeToLive = 5.0f;

    for (auto it = liveClients->begin(); it != liveClients->end(); )
    {
        if (it->second > timeToLive)
            it = liveClients->erase(it); // erase returns the next valid iterator
        else
            ++it;
    }

    std::vector<Entity*> entities = entityPool_.getActiveEntities();

    for (Entity* entity : entities) {
        if (!entity)
            continue;

        entity->update(deltaTime);


    }
}

void ServerEntityManager::addTexture(int textureID, int framesInTexture) {
    textures[textureID] = new Texture();
    Texture *texture = textures[textureID];
    texture->framesInTexture = framesInTexture;
    texture->texture = nullptr;
}
