#include "ServerEntityManager.h"
#include "../debug_system.h"
#include "../entity.h"
#include "../structs.h"
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <sstream>

ServerEntityManager::ServerEntityManager() : frameCounter(0), entityPool_(10000) {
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
             "ServerEntityManager initialized with " + std::to_string(entityCap) +
                 " entity capacity and " + std::to_string(textureCap) +
                 " texture capacity");
}

EntityID ServerEntityManager::createEntity(OrderedPair position, OrderedPair scaling,
                                     int textureID, int clientId) {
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

EntityID ServerEntityManager::createEntity(ShapeType shapeType, OrderedPair position,
                                     OrderedPair scaling, int textureID,
                                     float mass, float rotation,
                                     std::vector<SDL_FPoint> points) {
    EntityID id = createEntityHelper(position, scaling, textureID);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "ServerEntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

EntityID ServerEntityManager::createEntity(ShapeType shapeType, OrderedPair position,
                                     OrderedPair scaling, int textureID,
                                     float mass, float rotation, float radius) {
    EntityID id = createEntityHelper(position, scaling, textureID);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "ServerEntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

EntityID ServerEntityManager::createEntity(ShapeType shapeType, OrderedPair position,
                                     OrderedPair scaling, int textureID,
                                     float mass, float rotation, float width,
                                     float height) {
    EntityID id = createEntityHelper(position, scaling, textureID);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "ServerEntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}
EntityID ServerEntityManager::createEntityHelper(OrderedPair position,
                                           OrderedPair scaling, int textureID) {
    EntityID id = entityPool_.createEntity();
    if (!id.isValid()) {
        std::cerr << "ServerEntityManager: Failed to create entity in pool"
                  << std::endl;
        return INVALID_ENTITY_ID;
    }

    Entity *entity = entityPool_.getEntity(id);
    if (!entity) {
        std::cerr
            << "ServerEntityManager: Failed to get entity from pool after creation"
            << std::endl;
        entityPool_.destroyEntity(id);
        return INVALID_ENTITY_ID;
    }

    entity->position->x = position.x;
    entity->position->y = position.y;
    entity->scaling->x = scaling.x;
    entity->scaling->y = scaling.y;

    if (textureID >= 0 && textureID < textures.size()) {
        setEntityTexture(entity, textureID);
        entity->textureID = textureID;
    } else if (textureID >= 0) {
        std::cerr << "ServerEntityManager: Invalid textureID " << textureID
                  << " (texture count: " << textures.size() << ")" << std::endl;
    }

    std::cout << "ServerEntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;

    return id;
}

EntityID ServerEntityManager::createScaledEntity(OrderedPair basePosition,
                                           OrderedPair baseScaling,
                                           int textureID, int framesInTexture) {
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

    DEBUG_LOG("ServerEntityManager", "Scheduling entity destruction for ID (index: " +
                                   std::to_string(id.index) + ", generation: " +
                                   std::to_string(id.generation) + ")");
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

int ServerEntityManager::loadTexture(SDL_Renderer *renderer, const char *filePath,
                               int framesInTexture) {
    SDL_Texture *texture = IMG_LoadTexture(renderer, filePath);
    if (!texture) {
        std::cerr << "Failed to load texture " << filePath << ": "
                  << SDL_GetError() << std::endl;
        return -1;
    }

    float width, height;
    SDL_GetTextureSize(texture, &width, &height);

    Texture *textureStruct = new Texture();
    textureStruct->texture = texture;
    textureStruct->srcRect = {0, 0, width, height};
    textureStruct->dstRect = {0, 0, width, height};
    textureStruct->framesInTexture = framesInTexture;

    TRACK_ALLOCATION("Texture", sizeof(Texture), textureStruct);
    textures.push_back(textureStruct);
    return static_cast<int>(textures.size() - 1);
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
        entity->hitbox.w = texture->srcRect.w /
                           entity->texture->framesInTexture *
                           entity->scaling->x;
        entity->hitbox.h = texture->srcRect.h * entity->scaling->y;
        entity->hitbox.x = entity->position->x;
        entity->hitbox.y = entity->position->y;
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

        entity->hitbox.x = entity->position->x;
        entity->hitbox.y = entity->position->y;

        if (entity->texture && entity->texture->framesInTexture > 1) {
            if (frameCounter % ANIMATION_DELAY == 0) {
                entity->currentFrame = (entity->currentFrame + 1) %
                                       entity->texture->framesInTexture;
            }
        }
    }
}

void ServerEntityManager::renderEntities(SDL_Renderer *renderer) {
    std::vector<EntityID> activeIds = entityPool_.getActiveEntities();

    float halfX;
    float halfY;
    SDL_FRect srcRect;
    for (EntityID id : activeIds) {
        Entity *entity = this->getEntity(id);
        if (!entity || !entity->texture)
            continue;

        srcRect = entity->texture->srcRect;
        if (entity->texture->framesInTexture > 1) {
            float frameWidth = srcRect.w / entity->texture->framesInTexture;
            srcRect.x = entity->currentFrame * frameWidth;
            srcRect.w = frameWidth;
        }

        halfX = srcRect.w * entity->scaling->x / 2;
        halfY = srcRect.h * entity->scaling->y / 2;
        SDL_FRect dstRect = {
            entity->position->x - halfX, entity->position->y - halfY,
            srcRect.w * entity->scaling->x, srcRect.h * entity->scaling->y};

        SDL_RenderTexture(renderer, entity->texture->texture, &srcRect,
                          &dstRect);
    }
}

void ServerEntityManager::renderDebug(SDL_Renderer *renderer) {
    std::vector<EntityID> activeIds = entityPool_.getActiveEntities();
    std::vector<SDL_FPoint> currentPoints = {};

    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

    for (EntityID id : activeIds) {
        Entity *entity = entityPool_.getEntity(id);
        if (!entity || !entity->texture)
            continue;
        currentPoints = entity->vertices;
        SDL_FPoint Current = {currentPoints[0]};
        SDL_FPoint Next = {currentPoints[1]};
        for (int i = 0; i < entity->vertices.size() - 1; i++) {
            Current = currentPoints[i];
            Next = currentPoints[i + 1];
            SDL_RenderLine(renderer, Current.x, Current.y, Next.x, Next.y);
        }
        SDL_RenderLine(renderer, currentPoints[currentPoints.size() - 1].x,
                       currentPoints[currentPoints.size() - 1].y,
                       currentPoints[0].x, currentPoints[0].y);
    }
}
