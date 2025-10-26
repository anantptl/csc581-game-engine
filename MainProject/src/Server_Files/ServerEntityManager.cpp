// this file was restructred from a file that had minor AI assistance

#include "ServerEntityManager.h"
#include "../data_structs.h"
#include "../debug_system.h"
#include "../entity.h"
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <sstream>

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
    entity->ownerClientId = clientId;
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

    entity->position->x = position.x;
    entity->position->y = position.y;
    entity->scaling->x = scaling.x;
    entity->scaling->y = scaling.y;

    entity->textureID = textureID;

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
    Texture *texture = getTexture(textureID);
    if (texture && entity) {
        entity->texture = texture;
        entity->textureBox.w = texture->srcRect.w /
                           entity->texture->framesInTexture *
                           entity->scaling->x;
        entity->textureBox.h = texture->srcRect.h * entity->scaling->y;
        entity->textureBox.x = entity->position->x;
        entity->textureBox.y = entity->position->y;
    }
}

void ServerEntityManager::updateEntities(float deltaTime) {
    frameCounter++;

    std::vector<EntityID> activeIds = entityPool_.getActiveEntities();

    for (EntityID id : activeIds) {
        Entity *entity = entityPool_.getEntity(id);
        if (!entity)
            continue;

        if ((entity->velocity || entity->acceleration) &&
            entity->physicsApplied) {
            entity->velocity->direction.x +=
                entity->acceleration->direction.x * deltaTime;
            entity->velocity->direction.y +=
                entity->acceleration->direction.y * deltaTime;
            // Clear per-frame acceleration to avoid unbounded accumulation
            entity->acceleration->direction = {0.0f, 0.0f};
            entity->position->x += entity->velocity->direction.x * deltaTime;
            entity->position->y += entity->velocity->direction.y * deltaTime;
        } else if (entity->velocity) {
            entity->position->x += entity->velocity->direction.x *
                                   entity->velocity->magnitude * deltaTime;
            entity->position->y += entity->velocity->direction.y *
                                   entity->velocity->magnitude * deltaTime;
        }

        for (int i = 0; i < entity->vertices.size(); i++) {
            entity->vertices[i].x =
                entity->verticesStable[i].x + entity->position->x;
            entity->vertices[i].y =
                entity->verticesStable[i].y + entity->position->y;
        }

        entity->textureBox.x = entity->position->x;
        entity->textureBox.y = entity->position->y;
    }
}
