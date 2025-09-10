#pragma once
#include "destruction_queue.h"
#include "entity.h"
#include "entity_id.h"
#include "entity_pool.h"
#include "structs.h"
#include <SDL3/SDL.h>
#include <vector>
#include <string>

/** @brief Number of frames between animation updates for sprite sheet
 * animations */
const int ANIMATION_DELAY = 50;

/**
 * @class EntityManager
 * @brief Singleton class that manages all game entities and textures with
 * index-based system
 *
 * The EntityManager is responsible for creating, updating, rendering, and
 * destroying entities using an index-based system with memory pooling and
 * deferred destruction. It also handles texture loading and management. Uses
 * singleton pattern to ensure only one instance exists throughout the
 * application.
 */
class EntityManager {
  public:
    /**
     * @brief Gets the singleton instance of EntityManager
     * @return Reference to the EntityManager instance
     *
     * Creates and returns the single instance of EntityManager.
     * Should be called after init() to ensure proper initialization.
     */
    static EntityManager &getInstance() {
        static EntityManager instance;
        return instance;
    }

    /** @brief Deleted copy constructor to enforce singleton pattern */
    EntityManager(const EntityManager &) = delete;

    /** @brief Deleted assignment operator to enforce singleton pattern */
    EntityManager &operator=(const EntityManager &) = delete;

    /**
     * @brief Initializes the EntityManager with capacity limits
     * @param entityCap Maximum number of entities to pre-allocate space for
     * @param textureCap Maximum number of textures to pre-allocate space for
     */
    void init(int entityCap, int textureCap);

    /**
     * @brief Loads a texture from file and returns its ID
     * @param renderer SDL renderer to use for texture creation
     * @param filePath Path to the texture file
     * @return Texture ID on success, -1 on failure
     */
    int loadTexture(SDL_Renderer *renderer, const char *filePath);

    /**
     * @brief Retrieves a texture by its ID
     * @param textureID The ID of the texture to retrieve
     * @return Pointer to Texture struct, or nullptr if ID is invalid
     */
    Texture *getTexture(int textureID);

    /**
     * @brief Assigns a texture to an entity and updates its hitbox
     * @param entity The entity to assign the texture to
     * @param textureID The ID of the texture to assign
     */
    void setEntityTexture(Entity *entity, int textureID);

    /**
     * @brief Creates a new entity with specified parameters
     * @param position Initial position of the entity (default: {0,0})
     * @param scaling Initial scaling of the entity (default: {1,1})
     * @param textureID ID of texture to assign (default: -1 for no texture)
     * @return EntityID of the newly created entity, or INVALID_ENTITY_ID if
     * creation failed
     */
    EntityID createEntity(OrderedPair position = {0, 0},
                          OrderedPair scaling = {1, 1}, int textureID = -1,
                          int framesInTexture = 1);

    /**
     * @brief Creates a new entity with scaled parameters based on current
     * window size
     * @param basePosition Base position to scale
     * @param baseScaling Base scaling to apply
     * @param textureID ID of texture to assign
     * @return EntityID of the newly created entity, or INVALID_ENTITY_ID if
     * creation failed
     */
    EntityID createScaledEntity(OrderedPair basePosition,
                                OrderedPair baseScaling, int textureID,
                                int framesInTexture = 1);

    /**
     * @brief Legacy method for backward compatibility - creates entity and
     * returns pointer
     * @param position Initial position of the entity (default: {0,0})
     * @param scaling Initial scaling of the entity (default: {1,1})
     * @param textureID ID of texture to assign (default: -1 for no texture)
     * @return Pointer to the newly created entity, or nullptr if creation
     * failed
     * @deprecated Use createEntity() and getEntity() instead
     */
    Entity *instantiateEntity(OrderedPair position = {0, 0},
                              OrderedPair scaling = {1, 1}, int textureID = -1,
                              int framesInTexture = 1);

    /**
     * @brief Legacy method for backward compatibility
     * @deprecated Use createScaledEntity() and getEntity() instead
     */
    Entity *instantiateScaledEntity(OrderedPair basePosition,
                                    OrderedPair baseScaling, int textureID,
                                    int framesInTexture = 1);

    /**
     * @brief Destroy an entity immediately
     * @param id EntityID of the entity to destroy
     * @return True if entity was successfully destroyed, false if ID is invalid
     */
    bool destroyEntityImmediate(EntityID id);

    /**
     * @brief Schedule an entity for deferred destruction
     * @param id EntityID of the entity to destroy
     *
     * Adds the entity to the destruction queue for safe removal at the end of
     * the frame. This is the preferred method for destroying entities during
     * iteration.
     */
    void destroyEntity(EntityID id);

    /**
     * @brief Get entity by EntityID
     * @param id EntityID to look up
     * @return Pointer to entity, or nullptr if ID is invalid
     */
    Entity *getEntity(EntityID id) const;

    /**
     * @brief Check if an EntityID is valid
     * @param id EntityID to validate
     * @return True if ID is valid and points to an active entity
     */
    bool isValidEntity(EntityID id) const;

    /**
     * @brief Process all pending destructions
     *
     * Should be called at the end of each frame to safely destroy entities
     * that were scheduled for destruction.
     */
    void processDestructions();

    /**
     * @brief Updates all entities with physics and animation
     * @param deltaTime Time elapsed since last update in seconds
     */
    void updateEntities(float deltaTime);

    /**
     * @brief Renders all entities to the screen
     * @param renderer SDL renderer to use for drawing
     */
    void renderEntities(SDL_Renderer *renderer);

    /**
     * @brief Gets all active EntityIDs (for iteration)
     * @return Vector of all active EntityIDs
     */
    std::vector<EntityID> getActiveEntities() const;

    /**
     * @brief Legacy method for backward compatibility
     * @return Reference to the vector containing all entity pointers
     * @deprecated Use getActiveEntities() and getEntity() instead
     */
    std::vector<Entity *> &getEntities();

    /**
     * @brief Get entity pool statistics
     * @return String containing pool statistics for debugging
     */
    std::string getPoolStats() const;

  private:
    /** @brief Private constructor to enforce singleton pattern */
    EntityManager();

    /** @brief Private destructor to enforce singleton pattern */
    ~EntityManager();

    /** @brief Entity pool for efficient memory management */
    EntityPool entityPool_;

    /** @brief Destruction queue for deferred entity removal */
    DestructionQueue destructionQueue_;

    /** @brief Vector storing all loaded textures */
    std::vector<Texture *> textures;

    /** @brief Counter for animation timing */
    int frameCounter;

    /** @brief Legacy vector for backward compatibility */
    std::vector<Entity *> legacyEntities_;

    /**
     * @brief Adds an entity to the legacy entities vector (for backward
     * compatibility)
     * @param entity Pointer to the entity to add
     */
    void addEntity(Entity *entity);

    /**
     * @brief Removes an entity from the legacy entities vector (for backward
     * compatibility)
     * @param entity Pointer to the entity to remove
     * @return True if entity was found and removed, false otherwise
     */
    bool removeEntity(Entity *entity);

    /**
     * @brief Updates the legacy entities vector to match the entity pool
     *
     * This method synchronizes the legacy vector with the current state of the
     * entity pool. Used for backward compatibility with existing code.
     */
    void updateLegacyEntities();
};