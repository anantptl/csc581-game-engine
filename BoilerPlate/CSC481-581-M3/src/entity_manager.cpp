#include <algorithm>
#include <iostream>
#include <SDL3_image/SDL_image.h>
#include "structs.h"
#include "entity.h"
#include "entity_manager.h"
#include "window_manager.h"

/**
 * @brief Private constructor that initializes the EntityManager
 * 
 * Initializes frame counter for animation timing. Called only by getInstance().
 */
EntityManager::EntityManager() : frameCounter(0) {
}

/**
 * @brief Destructor that cleans up all entities and textures
 * 
 * Deletes all entities and their associated memory, then cleans up
 * all loaded textures and their SDL resources.
 */
EntityManager::~EntityManager() {
    for (Entity* entity : entities) {
        delete entity;
    }
    entities.clear();
    
    for (Texture* texture : textures) {
        if (texture && texture->texture) {
            SDL_DestroyTexture(texture->texture);
        }
        delete texture;
    }
    textures.clear();
}

/**
 * @brief Gets the singleton instance of EntityManager
 * @return Reference to the EntityManager instance
 * 
 * Creates and returns the single instance of EntityManager.
 * Should be called after init() to ensure proper initialization.
 */
EntityManager& EntityManager::getInstance() {
    static EntityManager instance; 
    return instance;
}

/**
 * @brief Initializes the EntityManager with capacity limits
 * @param entityCap Maximum number of entities to pre-allocate space for
 * @param textureCap Maximum number of textures to pre-allocate space for
 * 
 * Pre-allocates memory for the specified number of entities and textures
 * to improve performance and reduce memory reallocations.
 */
void EntityManager::init(int entityCap, int textureCap) {
    entities.reserve(entityCap);
    textures.reserve(textureCap);
}


/**
 * @brief Creates a new entity with specified parameters
 * @param position Initial position of the entity
 * @param scaling Initial scaling of the entity
 * @param textureID ID of texture to assign (-1 for no texture)
 * @return Pointer to the newly created entity
 * 
 * Creates a new entity, sets its position and scaling, assigns a texture
 * if provided, and adds it to the entities list.
 */
Entity* EntityManager::instantiateEntity(OrderedPair position, OrderedPair scaling, int textureID) {
    Entity* newEntity = new Entity();
    
    newEntity->position->x = position.x;
    newEntity->position->y = position.y;
    newEntity->scaling->x = scaling.x;
    newEntity->scaling->y = scaling.y;
    
    if (textureID >= 0 && textureID < textures.size()) {
        setEntityTexture(newEntity, textureID);
    }
    
    addEntity(newEntity);
    return newEntity;
}

/**
 * @brief Creates a new entity with scaled parameters based on current window size
 * @param basePosition Base position to scale
 * @param baseScaling Base scaling to apply
 * @param textureID ID of texture to assign
 * @return Pointer to the newly created entity
 */
Entity* EntityManager::instantiateScaledEntity(OrderedPair basePosition, OrderedPair baseScaling, int textureID) {
    // Since we now use logical coordinates, just call instantiateEntity directly
    return instantiateEntity(basePosition, baseScaling, textureID);
}

/**
 * @brief Adds an entity to the entities vector
 * @param entity Pointer to the entity to add
 * 
 * Adds the specified entity to the internal entities vector.
 * Used internally by instantiateEntity().
 */
void EntityManager::addEntity(Entity* entity) {
    entities.push_back(entity);
}

/**
 * @brief Removes an entity from the entities vector
 * @param entity Pointer to the entity to remove
 * @return True if entity was found and removed, false otherwise
 * 
 * Removes the specified entity from the internal entities vector.
 * Note: Does not delete the entity memory, just removes the pointer.
 */
bool EntityManager::removeEntity(Entity* entity) {
    entities.erase(std::remove(entities.begin(), entities.end(), entity), entities.end());
    return true;
}

/**
 * @brief Loads a texture from file and returns its ID
 * @param renderer SDL renderer to use for texture creation
 * @param filePath Path to the texture file
 * @return Texture ID on success, -1 on failure
 * 
 * Loads a texture using SDL3_image, creates a Texture struct with
 * source and destination rectangles, and returns an ID for reference.
 */
int EntityManager::loadTexture(SDL_Renderer* renderer, const char* filePath) {
    SDL_Texture* texture = IMG_LoadTexture(renderer, filePath);
    if (!texture) {
        std::cerr << "Failed to load texture " << filePath << ": " << SDL_GetError() << std::endl;
        return -1;
    }
    
    float width, height;
    SDL_GetTextureSize(texture, &width, &height);
    
    Texture* textureStruct = new Texture();
    textureStruct->texture = texture;
    textureStruct->srcRect = {0, 0, width, height};
    textureStruct->dstRect = {0, 0, width, height};
    
    textures.push_back(textureStruct);
    return static_cast<int>(textures.size() - 1);
}

/**
 * @brief Retrieves a texture by its ID
 * @param textureID The ID of the texture to retrieve
 * @return Pointer to Texture struct, or nullptr if ID is invalid
 * 
 * Returns the texture associated with the given ID, or nullptr
 * if the ID is out of range.
 */
Texture* EntityManager::getTexture(int textureID) {
    if (textureID >= 0 && textureID < textures.size()) {
        return textures[textureID];
    }
    return nullptr;
}

/**
 * @brief Assigns a texture to an entity and updates its hitbox
 * @param entity The entity to assign the texture to
 * @param textureID The ID of the texture to assign
 * 
 * Assigns the specified texture to the entity and updates the entity's
 * hitbox dimensions based on the texture size and entity scaling.
 */
void EntityManager::setEntityTexture(Entity* entity, int textureID) {
    Texture* texture = getTexture(textureID);
    if (texture && entity) {
        entity->texture = texture;
        
        entity->hitbox.w = texture->srcRect.w * entity->scaling->x;
        entity->hitbox.h = texture->srcRect.h * entity->scaling->y;
        entity->hitbox.x = entity->position->x;
        entity->hitbox.y = entity->position->y;
    }
}

/**
 * @brief Updates all entities with physics and animation
 * @param deltaTime Time elapsed since last update in seconds
 * 
 * Updates entity positions based on velocity, handles physics vs non-physics
 * entities differently, updates hitboxes, and advances sprite animations.
 */
void EntityManager::updateEntities(float deltaTime) {
    frameCounter++;
    
    for (Entity* entity : entities) {
        if (!entity) continue;
        
        if (entity->velocity && entity->physicsApplied) {
            entity->position->x += entity->velocity->direction.x * deltaTime;
            entity->position->y += entity->velocity->direction.y * deltaTime;
        } else if (entity->velocity) {
            entity->position->x += entity->velocity->direction.x * entity->velocity->magnitude * deltaTime;
            entity->position->y += entity->velocity->direction.y * entity->velocity->magnitude * deltaTime;
        }
        
        entity->hitbox.x = entity->position->x;
        entity->hitbox.y = entity->position->y;
        
        if (entity->texture && entity->framesInTexture > 1) {
            if (frameCounter % ANIMATION_DELAY == 0) {
                entity->currentFrame = (entity->currentFrame + 1) % entity->framesInTexture;
            }
        }
    }
}

/**
 * @brief Renders all entities to the screen
 * @param renderer SDL renderer to use for drawing
 * 
 * Iterates through all entities and renders them with their current
 * animation frame, position, and scaling. Handles sprite sheet animations
 * by calculating appropriate source rectangles.
 */
void EntityManager::renderEntities(SDL_Renderer* renderer) {
    for (Entity* entity : entities) {
        if (!entity || !entity->texture) continue;
        
        SDL_FRect srcRect = entity->texture->srcRect;
        if (entity->framesInTexture > 1) {
            float frameWidth = srcRect.w / entity->framesInTexture;
            srcRect.x = entity->currentFrame * frameWidth;
            srcRect.w = frameWidth;
        }
        
        SDL_FRect dstRect = {
            entity->position->x,
            entity->position->y,
            srcRect.w * entity->scaling->x,
            srcRect.h * entity->scaling->y
        };
        
        SDL_RenderTexture(renderer, entity->texture->texture, &srcRect, &dstRect);
    }
}

