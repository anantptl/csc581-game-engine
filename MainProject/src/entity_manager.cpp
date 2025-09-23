#include "entity_manager.h"
#include "entity.h"
#include "structs.h"
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <sstream>

/**
 * @brief Private constructor that initializes the EntityManager
 *
 * Initializes frame counter for animation timing and entity pool. Called only
 * by getInstance().
 */
EntityManager::EntityManager() : frameCounter(0), entityPool_(10000) {}

/**
 * @brief Destructor that cleans up all entities and textures
 *
 * The entity pool destructor will handle entity cleanup automatically.
 * Cleans up all loaded textures and their SDL resources.
 */
EntityManager::~EntityManager() {
    /**
     * @brief Entity pool destructor handles entity cleanup
     * Clear destruction queue
     */
    destructionQueue_.clear();

    /**
     * @brief Clean up textures
     */
    for (Texture *texture : textures) {
        if (texture && texture->texture) {
            SDL_DestroyTexture(texture->texture);
        }
        delete texture;
    }
    textures.clear();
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
    /**
     * @brief Initialize entity pool with specified capacity
     */
    entityPool_ = EntityPool(entityCap);

    /**
     * @brief Pre-allocate texture storage
     */
    textures.reserve(textureCap);

    std::cout << "EntityManager initialized with " << entityCap
              << " entity capacity and " << textureCap << " texture capacity"
              << std::endl;
}

//default
EntityID EntityManager::createEntity(OrderedPair position, OrderedPair scaling, int textureID,
    int framesInTexture) {
    EntityID id = createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity* entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

//Polygon overload
EntityID EntityManager::createEntity(ShapeType shapeType, OrderedPair position, OrderedPair scaling, int textureID,
    int framesInTexture, float mass, float rotation, std::vector<SDL_FPoint> points) {
    EntityID id = createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity* entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

//Circle overload
EntityID EntityManager::createEntity(ShapeType shapeType, OrderedPair position, OrderedPair scaling, int textureID,
    int framesInTexture, float mass, float rotation, float radius) {
    EntityID id = createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity* entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}

//ellipse overload
EntityID EntityManager::createEntity(ShapeType shapeType, OrderedPair position, OrderedPair scaling, int textureID,
    int framesInTexture, float mass, float rotation, float width, float height) {
    EntityID id = createEntityHelper(position, scaling, textureID, framesInTexture);
    Entity* entity = entityPool_.getEntity(id);
    entity->initializeVariables();
    std::cout << "EntityManager: Created entity with ID (index: " << id.index
              << ", generation: " << id.generation << ")" << std::endl;
    return id;
}
/**
 * @brief Creates a new entity with specified parameters
 * @param position Initial position of the entity
 * @param scaling Initial scaling of the entity
 * @param textureID ID of texture to assign (-1 for no texture)
 * @return EntityID of the newly created entity, or INVALID_ENTITY_ID if
 * creation failed
 *
 * Creates a new entity in the entity pool, sets its position and scaling,
 * assigns a texture if provided, and returns its EntityID.
 */
EntityID EntityManager::createEntityHelper(OrderedPair position, OrderedPair scaling, int textureID, int framesInTexture) {
    /**
     * @brief Create entity in pool
     */
    EntityID id = entityPool_.createEntity();
    if (!id.isValid()) {
        std::cerr << "EntityManager: Failed to create entity in pool"
                  << std::endl;
        return INVALID_ENTITY_ID;
    }

    /**
     * @brief Get the entity and configure it
     */
    Entity *entity = entityPool_.getEntity(id);
    if (!entity) {
        std::cerr
            << "EntityManager: Failed to get entity from pool after creation"
            << std::endl;
        entityPool_.destroyEntity(id);
        return INVALID_ENTITY_ID;
    }

    /**
     * @brief Set entity properties
     */
    entity->position->x = position.x;
    entity->position->y = position.y;
    entity->scaling->x = scaling.x;
    entity->scaling->y = scaling.y;
    entity->framesInTexture = framesInTexture;

    /**
     * @brief Assign texture if provided
     */
    if (textureID >= 0 && textureID < textures.size()) {
        setEntityTexture(entity, textureID);
    } else if (textureID >= 0) {
        std::cerr << "EntityManager: Invalid textureID " << textureID
                  << " (texture count: " << textures.size() << ")" << std::endl;
    }

    return id;
}


/**
 * @brief Destroy an entity immediately
 * @param id EntityID of the entity to destroy
 * @return True if entity was successfully destroyed, false if ID is invalid
 */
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

/**
 * @brief Schedule an entity for deferred destruction
 * @param id EntityID of the entity to destroy
 *
 * Adds the entity to the destruction queue for safe removal at the end of the
 * frame. This is the preferred method for destroying entities during iteration.
 */
void EntityManager::destroyEntity(EntityID id) {
    if (!id.isValid()) {
        std::cerr
            << "EntityManager: Cannot schedule destruction of invalid EntityID"
            << std::endl;
        return;
    }

    destructionQueue_.scheduleDestruction(id);
}

/**
 * @brief Get entity by EntityID
 * @param id EntityID to look up
 * @return Pointer to entity, or nullptr if ID is invalid
 */
Entity *EntityManager::getEntity(EntityID id) const {
    return entityPool_.getEntity(id);
}

/**
 * @brief Check if an EntityID is valid
 * @param id EntityID to validate
 * @return True if ID is valid and points to an active entity
 */
bool EntityManager::isValidEntity(EntityID id) const {
    return entityPool_.isValid(id);
}

/**
 * @brief Process all pending destructions
 *
 * Should be called at the end of each frame to safely destroy entities
 * that were scheduled for destruction.
 */
void EntityManager::processDestructions() {
    destructionQueue_.processDestructions(*this);
}

/**
 * @brief Gets all active EntityIDs (for iteration)
 * @return Vector of all active EntityIDs
 */
std::vector<EntityID> EntityManager::getActiveEntities() const {
    return entityPool_.getActiveEntities();
}

/**
 * @brief Get entity pool statistics
 * @return String containing pool statistics for debugging
 */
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

/**
 * @brief Loads a texture from file and returns its ID
 * @param renderer SDL renderer to use for texture creation
 * @param filePath Path to the texture file
 * @return Texture ID on success, -1 on failure
 *
 * Loads a texture using SDL3_image, creates a Texture struct with
 * source and destination rectangles, and returns an ID for reference.
 */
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

/**
 * @brief Retrieves a texture by its ID
 * @param textureID The ID of the texture to retrieve
 * @return Pointer to Texture struct, or nullptr if ID is invalid
 *
 * Returns the texture associated with the given ID, or nullptr
 * if the ID is out of range.
 */
Texture *EntityManager::getTexture(int textureID) {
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



/**
 * @brief Updates all entities with physics and animation
 * @param deltaTime Time elapsed since last update in seconds
 *
 * Updates entity positions based on velocity, handles physics vs non-physics
 * entities differently, updates hitboxes, and advances sprite animations.
 */
void EntityManager::updateEntities(float deltaTime) {
    frameCounter++;

    /**
     * @brief Get all active entities from the pool
     */
    std::vector<EntityID> activeIds = entityPool_.getActiveEntities();

    for (EntityID id : activeIds) {
        Entity *entity = entityPool_.getEntity(id);
        if (!entity)
            continue;

        if (entity->velocity && entity->physicsApplied) {
            entity->position->x += entity->velocity->direction.x * deltaTime;
            entity->position->y += entity->velocity->direction.y * deltaTime;
        } else if (entity->velocity) {
            entity->position->x += entity->velocity->direction.x *
                                   entity->velocity->magnitude * deltaTime;
            entity->position->y += entity->velocity->direction.y *
                                   entity->velocity->magnitude * deltaTime;
        }

        for (int i = 0; i < entity->vertices.size(); i++) {
            entity->vertices[i].x = entity->verticesStable[i].x + entity->position->x;
            entity->vertices[i].y = entity->verticesStable[i].y + entity->position->y;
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

/**
 * @brief Renders all entities to the screen
 * @param renderer SDL renderer to use for drawing
 *
 * Iterates through all entities and renders them with their current
 * animation frame, position, and scaling. Handles sprite sheet animations
 * by calculating appropriate source rectangles.
 */
void EntityManager::renderEntities(SDL_Renderer *renderer) {
    /**
     * @brief Get all active entities from the pool
     */
    std::vector<EntityID> activeIds = entityPool_.getActiveEntities();

    for (EntityID id : activeIds) {
        Entity *entity = entityPool_.getEntity(id);
        if (!entity || !entity->texture)
            continue;

        SDL_FRect srcRect = entity->texture->srcRect;
        if (entity->framesInTexture > 1) {
            float frameWidth = srcRect.w / entity->framesInTexture;
            srcRect.x = entity->currentFrame * frameWidth;
            srcRect.w = frameWidth;
        }

        SDL_FRect dstRect = {entity->position->x, entity->position->y,
                             srcRect.w * entity->scaling->x,
                             srcRect.h * entity->scaling->y};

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
            currentPoints[0].x,
            currentPoints[0].y);
    }
}
