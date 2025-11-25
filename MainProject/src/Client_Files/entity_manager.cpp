// this file was created with minor AI Assistance

#include "entity_manager.h"
#include "../data_structs.h"
#include "../debug_system.h"
#include "../entity.h"
#include "../EventSystem/EventTypes.h"
#include "../EventSystem/Event.h"
#include "../camera_manager.h"
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <sstream>

// extern Camera Manager (apatel29)
// Why extern? I did not really see an easy way to get the camera manager from the game itself (Game/PeerGame.cpp) without a lot of refactoring
// So I found that extern is the easiest way to get the needed information into here
// Feel free to move this around and edit it as long as it maintains the functionality
extern CameraManager* g_CameraManager;

#include "../ComponentSystem/engineComponents.h"

EntityManager::EntityManager() : entityPool_(10000), physicsPool_(10000), graphicsPool_(10000) {
}

EntityManager::~EntityManager() {
    destructionQueue_.clear();

    for (Texture *texture : textures) {
        if (texture && texture->texture) {
            SDL_DestroyTexture(texture->texture);
        }
        if (texture) {
            delete texture;
        }
    }
    textures.clear();
}

void EntityManager::init(int entityCap, int textureCap, EventManager* eventManager) {
    this->eventManager = eventManager;
    entityPool_ = EntityPool(entityCap);
    textures.reserve(textureCap);
}

Entity* EntityManager::createEntity(FloatPair position, FloatPair scaling,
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
Entity* EntityManager::createEntity(ShapeType shapeType, FloatPair position,
                                     FloatPair scaling, int textureID,
                                     float mass, float rotation,
                                     std::vector<SDL_FPoint> points, int clientId) {
    Entity* entity = createEntityHelper(position, scaling, textureID, clientId);

    entity->initializeVariables();

    return entity;
}

//circles TODO: implement
Entity* EntityManager::createEntity(ShapeType shapeType, FloatPair position,
                                     FloatPair scaling, int textureID,
                                     float mass, float rotation, float radius, int clientId) {
    Entity* entity = createEntityHelper(position, scaling, textureID, clientId);

    entity->initializeVariables();

    return entity;
}

//ellipses TODO: implement
Entity* EntityManager::createEntity(ShapeType shapeType, FloatPair position,
                                     FloatPair scaling, int textureID,
                                     float mass, float rotation, float width,
                                     float height, int clientId) {
    Entity* entity = createEntityHelper(position, scaling, textureID, clientId);

    entity->initializeVariables();

    return entity;
}

Entity* EntityManager::createEntityHelper(FloatPair position,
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
        setEntityTexture(entity, textureID);
        gData->textureID = textureID;
    } else if (textureID >= 0) {
        std::cerr << "EntityManager: Invalid textureID " << textureID
                  << " (texture count: " << textures.size() << ")" << std::endl;
    }

    std::cout << "EntityManager: Created entity with ID (index: " << entity->entityID.index
              << ", generation: " << entity->entityID.generation << ")" << std::endl;

    return entity;
}

Entity* EntityManager::createScaledEntity(FloatPair basePosition,
                                           FloatPair baseScaling, int textureID,
                                           int clientId) {
    return createEntityHelper(basePosition, baseScaling, textureID, clientId);

}

bool EntityManager::destroyEntityImmediate(Entity* entity) {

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

void EntityManager::destroyEntity(Entity* entity) {
    DEBUG_LOG("EntityManager", "Scheduling entity destruction for ID (index: " +
                                   std::to_string(entity->entityID.index) + ", generation: " +
                                   std::to_string(entity->entityID.generation) + ")");
    physicsPool_.remove(entity->entityID);
    graphicsPool_.remove(entity->entityID);
    destructionQueue_.scheduleDestruction(entity);
}

Entity *EntityManager::getEntity(EntityID id) const {
    // TRACK_MUTEX_LOCK("EntityManager::accessMutex");
    std::lock_guard<std::mutex> lock(accessMutex);
    // TRACK_MUTEX_UNLOCK("EntityManager::accessMutex");

    Entity *entity = entityPool_.getEntity(id);
    if (entity) {
        // TRACK_ENTITY_ACCESS("getEntity", entity);
    } else {
        DEBUG_LOG("EntityManager",
                  "getEntity returned nullptr for ID (index: " +
                      std::to_string(id.index) +
                      ", generation: " + std::to_string(id.generation) + ")");
    }
    return entity;
}

bool EntityManager::isValidEntity(EntityID id) const {
    return entityPool_.isValid(id);
}

void EntityManager::processDestructions() {
    destructionQueue_.processDestructions(this->entityPool_);
}

std::vector<Entity*> EntityManager::getActiveEntities() const {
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

int EntityManager::loadTexture(SDL_Renderer *renderer, const char *filePath,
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

Texture *EntityManager::getTexture(int textureID) {
    if (textureID >= 0 && textureID < textures.size()) {
        return textures[textureID];
    }
    return nullptr;
}

void EntityManager::setEntityTexture(Entity *entity, int textureID) {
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

void EntityManager::updateEntities(float deltaTime) const {

    std::vector<Entity*> activeEntities = entityPool_.getActiveEntities();

    for (Entity* entity : activeEntities) {
        if (!entity)
            continue;

        entity->update(deltaTime);
    }
}


//this may be yeeted into a rendering component later if wanted
void EntityManager::renderEntities(SDL_Renderer *renderer) const {
    std::vector<Entity*> activeEntities = entityPool_.getActiveEntities();

    float halfX;
    float halfY;
    SDL_FRect srcRect;
    for (Entity* entity : activeEntities) {
        auto *gData = entity->getComponent<GraphicsData>();
        if (!entity || !gData->texture)
            continue;

        srcRect = gData->texture->srcRect;
        if (gData->texture->framesInTexture > 1) {
            float frameWidth = srcRect.w / gData->texture->framesInTexture;
            srcRect.x = gData->currentFrame * frameWidth;
            srcRect.w = frameWidth;
        }

        SDL_FPoint screenPos = g_CameraManager->worldToScreen(
            entity->getComponent<PhysicsData>()->position.x,
            entity->getComponent<PhysicsData>()->position.y
        );

        halfX = srcRect.w * gData->scaling.x / 2;
        halfY = srcRect.h * gData->scaling.y / 2;

        // Old rendering (Commented just in case something goes horribly wrong with the camera system)
        // SDL_FRect dstRect = {
        //     entity->position->x - halfX, entity->position->y - halfY,
        //     srcRect.w * entity->scaling->x, srcRect.h * entity->scaling->y};

        // Updated destRect to account for the camera system
        SDL_FRect dstRect = {
            screenPos.x - halfX,
            screenPos.y - halfY,
            srcRect.w * gData->scaling.x,
            srcRect.h * gData->scaling.y
        };

        SDL_RenderTexture(renderer, gData->texture->texture, &srcRect,
                          &dstRect);
    }
}

// Keeping old code in case there are some catastrophic errors from the new camera system
// Delete this code if it is not needed anymore

// void EntityManager::renderDebug(SDL_Renderer *renderer) {
//     std::vector<EntityID> activeIds = entityPool_.getActiveEntities();
//     std::vector<SDL_FPoint> currentPoints = {};

//     SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

//     for (EntityID id : activeIds) {
//         Entity *entity = entityPool_.getEntity(id);
//         if (!entity || !entity->texture)
//             continue;
//         currentPoints = entity->vertices;
//         SDL_FPoint Current = {currentPoints[0]};
//         SDL_FPoint Next = {currentPoints[1]};
//         for (int i = 0; i < entity->vertices.size() - 1; i++) {
//             Current = currentPoints[i];
//             Next = currentPoints[i + 1];
//             SDL_RenderLine(renderer, Current.x, Current.y, Next.x, Next.y);
//         }
//         SDL_RenderLine(
//             renderer,
//             currentPoints[currentPoints.size() - 1].x,
//             currentPoints[currentPoints.size() - 1].y,
//             currentPoints[0].x, currentPoints[0].y
//         );
//     }
// }

void EntityManager::renderDebug(SDL_Renderer *renderer) const {
    std::vector<Entity*> activeEntities = entityPool_.getActiveEntities();
    std::vector<SDL_FPoint> currentPoints = {};

    SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);

    for (Entity* entity : activeEntities) {
        auto *gData = entity->getComponent<GraphicsData>();
        if (!entity || !gData->texture)
            continue;
        currentPoints = entity->getComponent<PhysicsData>()->vertices;
        if (currentPoints.empty())
            continue;
        SDL_FPoint screenA;
        SDL_FPoint screenB;
        for (int i = 0; i < currentPoints.size() - 1; i++) {
            // Get points A and B
            screenA = g_CameraManager->worldToScreen(currentPoints[i].x, currentPoints[i].y);
            screenB = g_CameraManager->worldToScreen(currentPoints[i + 1].x, currentPoints[i + 1].y);
            // Draw line from point A to B
            SDL_RenderLine(renderer, screenA.x, screenA.y, screenB.x, screenB.y);
        }
        // Get the first and last points
        SDL_FPoint screenLast = g_CameraManager->worldToScreen(currentPoints.back().x, currentPoints.back().y);
        SDL_FPoint screenFirst = g_CameraManager->worldToScreen(currentPoints.front().x, currentPoints.front().y);
        // Render a line between the first and last point, closing the geometry
        SDL_RenderLine(renderer, screenLast.x, screenLast.y, screenFirst.x, screenFirst.y);
    }
}
