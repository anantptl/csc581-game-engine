#include "entity_manager.h"
#include "entity.h"
#include "structs.h"
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <sstream>

EntityManager::EntityManager() : frameCounter(0), entityPool_(10000) {}

EntityManager::~EntityManager() {
    destructionQueue_.clear();

    for (Texture *texture : textures) {
        if (texture && texture->texture) {
            SDL_DestroyTexture(texture->texture);
        }
        delete texture;
    }
    textures.clear();
}

void EntityManager::init(int entityCap, int textureCap) {
    entityPool_ = EntityPool(entityCap);

    textures.reserve(textureCap);

    std::cout << "EntityManager initialized with " << entityCap
              << " entity capacity and " << textureCap << " texture capacity"
              << std::endl;
}

EntityID EntityManager::createEntity(OrderedPair position, OrderedPair scaling,
                                     int textureID, int framesInTexture) {
    EntityID id =
        createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

EntityID EntityManager::createEntity(ShapeType shapeType, OrderedPair position,
                                     OrderedPair scaling, int textureID,
                                     int framesInTexture, float mass,
                                     float rotation,
                                     std::vector<SDL_FPoint> points) {
    EntityID id =
        createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

EntityID EntityManager::createEntity(ShapeType shapeType, OrderedPair position,
                                     OrderedPair scaling, int textureID,
                                     int framesInTexture, float mass,
                                     float rotation, float radius) {
    EntityID id =
        createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

EntityID EntityManager::createEntity(ShapeType shapeType, OrderedPair position,
                                     OrderedPair scaling, int textureID,
                                     int framesInTexture, float mass,
                                     float rotation, float width,
                                     float height) {
    EntityID id =
        createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity *entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}
EntityID EntityManager::createEntityHelper(OrderedPair position,
                                           OrderedPair scaling, int textureID,
                                           int framesInTexture) {
    EntityID id = entityPool_.createEntity();
    if (!id.isValid()) {
        std::cerr << "EntityManager: Failed to create entity in pool"
                  << std::endl;
        return INVALID_ENTITY_ID;
    }

    Entity *entity = entityPool_.getEntity(id);
    if (!entity) {
        std::cerr
            << "EntityManager: Failed to get entity from pool after creation"
            << std::endl;
        entityPool_.destroyEntity(id);
        return INVALID_ENTITY_ID;
    }

    entity->position->x = position.x;
    entity->position->y = position.y;
    entity->scaling->x = scaling.x;
    entity->scaling->y = scaling.y;
    entity->framesInTexture = framesInTexture;

    if (textureID >= 0 && textureID < textures.size()) {
        setEntityTexture(entity, textureID);
    } else if (textureID >= 0) {
        std::cerr << "EntityManager: Invalid textureID " << textureID
                  << " (texture count: " << textures.size() << ")" << std::endl;
    }

    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;

    return id;
}

EntityID EntityManager::createScaledEntity(OrderedPair basePosition,
                                           OrderedPair baseScaling,
                                           int textureID, int framesInTexture) {
    return createEntity(basePosition, baseScaling, textureID, framesInTexture);
}

bool EntityManager::destroyEntityImmediate(EntityID id) {
    if (!id.isValid()) {
        std::cerr << "EntityManager: Cannot destroy invalid EntityID"
                  << std::endl;
        return false;
    }

    bool success = entityPool_.destroyEntity(id);
    if (success) {
        std::cout << "EntityManager: Destroyed entity with ID (index: "
                  << id.index << ", generation: " << id.generation << ")"
                  << std::endl;
    }

    return success;
}

void EntityManager::destroyEntity(EntityID id) {
    if (!id.isValid()) {
        std::cerr
            << "EntityManager: Cannot schedule destruction of invalid EntityID"
            << std::endl;
        return;
    }

    destructionQueue_.scheduleDestruction(id);
}

Entity *EntityManager::getEntity(EntityID id) const {
    std::lock_guard<std::mutex> lock(accessMutex);
    return entityPool_.getEntity(id);
}

bool EntityManager::isValidEntity(EntityID id) const {
    return entityPool_.isValid(id);
}

void EntityManager::processDestructions() {
    destructionQueue_.processDestructions(*this);
}

std::vector<EntityID> EntityManager::getActiveEntities() const {
    return entityPool_.getActiveEntities();
}

std::string EntityManager::getPoolStats() const {
    std::ostringstream stats;
    stats << "EntityPool Stats:\n";
    stats << "  Active: " << entityPool_.getActiveCount() << "\n";
    stats << "  Free: " << entityPool_.getFreeCount() << "\n";
    stats << "  Max: " << entityPool_.getMaxEntities() << "\n";
    stats << "  Pending Destructions: " << destructionQueue_.getPendingCount()
          << "\n";
    return stats.str();
}

int EntityManager::loadTexture(SDL_Renderer *renderer, const char *filePath) {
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

    textures.push_back(textureStruct);
    return static_cast<int>(textures.size() - 1);
}

Texture *EntityManager::getTexture(int textureID) {
    if (textureID >= 0 && textureID < textures.size()) {
        return textures[textureID];
    }
    return nullptr;
}

void EntityManager::setEntityTexture(Entity *entity, int textureID) {
    Texture *texture = getTexture(textureID);
    if (texture && entity) {
        entity->texture = texture;

        entity->hitbox.w =
            texture->srcRect.w / entity->framesInTexture * entity->scaling->x;
        entity->hitbox.h = texture->srcRect.h * entity->scaling->y;
        entity->hitbox.x = entity->position->x;
        entity->hitbox.y = entity->position->y;
    }
}

void EntityManager::updateEntities(float deltaTime) {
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

        if (entity->texture && entity->framesInTexture > 1) {
            if (frameCounter % ANIMATION_DELAY == 0) {
                entity->currentFrame =
                    (entity->currentFrame + 1) % entity->framesInTexture;
            }
        }
    }
}

void EntityManager::renderEntities(SDL_Renderer *renderer) {
    std::vector<EntityID> activeIds = entityPool_.getActiveEntities();

    float halfX;
    float halfY;
    SDL_FRect srcRect;
    for (EntityID id : activeIds) {
        Entity *entity = entityPool_.getEntity(id);
        if (!entity || !entity->texture)
            continue;

        srcRect = entity->texture->srcRect;
        if (entity->framesInTexture > 1) {
            float frameWidth = srcRect.w / entity->framesInTexture;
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

void EntityManager::renderDebug(SDL_Renderer *renderer) {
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
