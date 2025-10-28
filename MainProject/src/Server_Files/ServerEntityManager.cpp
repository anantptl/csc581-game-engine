// this file was restructred from a file that had minor AI assistance

#include "ServerEntityManager.h"
#include "../data_structs.h"
#include "../debug_system.h"
#include "../entity.h"
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <sstream>

#include "../Server_GameClient_Code/Server_Object_Manager.h"

ServerEntityManager::ServerEntityManager()
    : frameCounter(0), entityPool_(10000) {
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

void ServerEntityManager::init(int entityCap, int textureCap) {
    DEBUG_LOG(
        "ServerEntityManager",
        "Initializing with entity capacity: " + std::to_string(entityCap) +
            ", texture capacity: " + std::to_string(textureCap));

    entityPool_ = EntityPool(entityCap);
    textures.reserve(textureCap);
    for (int i = 0; i < textureCap; i++) {
        textures.emplace_back(nullptr);
    }

    INFO_LOG("ServerEntityManager",
             "ServerEntityManager initialized with " +
                 std::to_string(entityCap) + " entity capacity and " +
                 std::to_string(textureCap) + " texture capacity");
}

EntityID ServerEntityManager::createEntity(FloatPair position,
                                           FloatPair scaling, int textureID,
                                           int clientId) {
    DEBUG_LOG("ServerEntityManager",
              "Creating entity at position (" + std::to_string(position.x) +
                  ", " + std::to_string(position.y) +
                  ") with textureID: " + std::to_string(textureID));

    EntityID id = createEntityHelper(position, scaling, textureID);
    if (!id.isValid()) {
        ERROR_LOG("ServerEntityManager",
                  "Failed to create entity - invalid ID returned");
        return INVALID_ENTITY_ID;
    }

    Entity *entity = entityPool_.getEntity(id);
    VALIDATE_POINTER_RETURN(entity, "ServerEntityManager", INVALID_ENTITY_ID);

    entity->initializeVariables();
    TRACK_ENTITY_CREATION("Entity", entity);

    INFO_LOG("ServerEntityManager",
             "Created entity with ID (index: " + std::to_string(id.index) +
                 ", generation: " + std::to_string(id.generation) + ")");
    entity->getComponent<EntityData>()->ownerClientId = clientId;
    return id;
}

EntityID ServerEntityManager::createEntity(ShapeType shapeType,
                                           FloatPair position,
                                           FloatPair scaling, int textureID,
                                           float mass, float rotation,
                                           std::vector<SDL_FPoint> points) {
    EntityID id = createEntityHelper(position, scaling, textureID);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "ServerEntityManager: Created entity with ID (index: "
              << id.index << ", generation: " << id.generation << ")"
              << std::endl;
    return id;
}

EntityID ServerEntityManager::createEntity(ShapeType shapeType,
                                           FloatPair position,
                                           FloatPair scaling, int textureID,
                                           float mass, float rotation,
                                           float radius) {
    EntityID id = createEntityHelper(position, scaling, textureID);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "ServerEntityManager: Created entity with ID (index: "
              << id.index << ", generation: " << id.generation << ")"
              << std::endl;
    return id;
}

EntityID ServerEntityManager::createEntity(ShapeType shapeType,
                                           FloatPair position,
                                           FloatPair scaling, int textureID,
                                           float mass, float rotation,
                                           float width, float height) {
    EntityID id = createEntityHelper(position, scaling, textureID);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "ServerEntityManager: Created entity with ID (index: "
              << id.index << ", generation: " << id.generation << ")"
              << std::endl;
    return id;
}
EntityID ServerEntityManager::createEntityHelper(FloatPair position,
                                                 FloatPair scaling,
                                                 int textureID) {
    EntityID id = entityPool_.createEntity();
    if (!id.isValid()) {
        std::cerr << "ServerEntityManager: Failed to create entity in pool"
                  << std::endl;
        return INVALID_ENTITY_ID;
    }

    Entity *entity = entityPool_.getEntity(id);
    if (!entity) {
        std::cerr << "ServerEntityManager: Failed to get entity from pool "
                     "after creation"
                  << std::endl;
        entityPool_.destroyEntity(id);
        return INVALID_ENTITY_ID;
    }
    entity->addComponent<PhysicsData>();
    entity->addComponent<EntityData>();
    entity->addComponent<GraphicsData>();
    entity->initComponents();
    auto *pData = entity->getComponent<PhysicsData>();
    auto *gData = entity->getComponent<GraphicsData>();
    pData->position->x = position.x;
    pData->position->y = position.y;
    gData->scaling->x = scaling.x;
    gData->scaling->y = scaling.y;

    gData->textureID = textureID;

    gData->texture = getTexture(textureID);


    std::cout << "ServerEntityManager: Created entity with ID (index: "
              << id.index << ", generation: " << id.generation << ")"
              << std::endl;

    return id;
}

EntityID ServerEntityManager::createScaledEntity(FloatPair basePosition,
                                                 FloatPair baseScaling,
                                                 int textureID,
                                                 int framesInTexture) {
    return createEntity(basePosition, baseScaling, textureID, framesInTexture);
}

bool ServerEntityManager::destroyEntityImmediate(EntityID id) {
    VALIDATE_ENTITY_ID_RETURN(id, "ServerEntityManager", false);

    DEBUG_LOG("ServerEntityManager",
              "Destroying entity immediately with ID (index: " +
                  std::to_string(id.index) +
                  ", generation: " + std::to_string(id.generation) + ")");

    bool success = entityPool_.destroyEntity(id);
    if (success) {
        INFO_LOG(
            "ServerEntityManager",
            "Destroyed entity with ID (index: " + std::to_string(id.index) +
                ", generation: " + std::to_string(id.generation) + ")");
    } else {
        ERROR_LOG("ServerEntityManager",
                  "Failed to destroy entity with ID (index: " +
                      std::to_string(id.index) +
                      ", generation: " + std::to_string(id.generation) + ")");
    }

    return success;
}

void ServerEntityManager::destroyEntity(EntityID id) {
    VALIDATE_ENTITY_ID(id, "ServerEntityManager");

    DEBUG_LOG("ServerEntityManager",
              "Scheduling entity destruction for ID (index: " +
                  std::to_string(id.index) +
                  ", generation: " + std::to_string(id.generation) + ")");
    destructionQueue_.scheduleDestruction(id);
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

bool ServerEntityManager::isValidEntity(EntityID id) const {
    return entityPool_.isValid(id);
}

void ServerEntityManager::processDestructions() {
    destructionQueue_.processDestructions(*this);
}

std::vector<EntityID> ServerEntityManager::getActiveEntities() const {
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
        gData->scaling->x;
        gData->textureBox.h = texture->srcRect.h * gData->scaling->y;
        gData->textureBox.x = pData->position->x;
        gData->textureBox.y = pData->position->y;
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

    std::vector<EntityID> activeIds = entityPool_.getActiveEntities();

    for (EntityID id : activeIds) {
        Entity *entity = entityPool_.getEntity(id);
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
