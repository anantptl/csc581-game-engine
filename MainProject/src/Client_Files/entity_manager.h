// this file was created with minor AI Assistance

#pragma once
#include "../destruction_queue.h"
#include "../entity.h"
#include "../entity_id.h"
#include "../entity_pool.h"
#include "../EventSystem/event_manager.h"
#include "../data_structs.h"
#include <SDL3/SDL.h>
#include <string>
#include <vector>


class Engine;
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
     * @param eventManager
     */
    void init(int entityCap, int textureCap, EventManager *eventManager);

    /**
     * @brief Loads a texture from file and returns its ID
     * @param renderer SDL renderer to use for texture creation
     * @param filePath Path to the texture file
     * @param framesInTexture
     * @return Texture ID on success, -1 on failure
     */
    int loadTexture(SDL_Renderer *renderer, const char *filePath,
                    int framesInTexture);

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
    Entity* createEntity(FloatPair position = {0.0f, 0.0f},
                          FloatPair scaling = {1.0f, 1.0f},
                          int textureID = -1, int clientId = -1, __uint128_t id = 0);

    Entity* createEntity(ShapeType shapeType = SHAPE_POLYGON,
                          FloatPair position = {0.0f, 0.0f},
                          FloatPair scaling = {1.0f, 1.0f},
                          int textureID = -1, float mass = 1.0f,
                          float rotation = 0.0f,
                          std::vector<SDL_FPoint> points = {}, int clientId = -1);

    Entity* createEntity(ShapeType shapeType = SHAPE_CIRCLE,
                          FloatPair position = {0.0f, 0.0f},
                          FloatPair scaling = {1.0f, 1.0f},
                          int textureID = -1, float mass = 1.0f,
                          float rotation = 0.0f, float radius = 0.0f, int clientId = -1);

    Entity* createEntity(ShapeType shapeType = SHAPE_ELLIPSE,
                          FloatPair position = {0.0f, 0.0f},
                          FloatPair scaling = {1.0f, 1.0f},
                          int textureID = -1, float mass = 1.0f,
                          float rotation = 0.0f, float width = 0,
                          float height = 0, int clientId = -1);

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

    /**
     * @brief Destroy an entity immediately
     * @param id EntityID of the entity to destroy
     * @return True if entity was successfully destroyed, false if ID is invalid
     */
    bool destroyEntityImmediate(Entity* id);

    /**
     * @brief Schedule an entity for deferred destruction
     * @param entity
     *
     * Adds the entity to the destruction queue for safe removal at the end of
     * the frame. This is the preferred method for destroying entities during
     * iteration.
     */
    void destroyEntity(Entity* entity);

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
    void updateEntities(float deltaTime) const;

    /**
     * @brief Renders all entities to the screen
     * @param renderer SDL renderer to use for drawing
     */
    void renderEntities(SDL_Renderer *renderer) const;

    /**
     *
     * @param renderer
     */
    void renderDebug(SDL_Renderer *renderer) const;

    /**
     * @brief Gets all active EntityIDs (for iteration)
     * @return Vector of all active EntityIDs
     */
    [[nodiscard]] std::vector<Entity*> getActiveEntities() const;

    /**
     * @brief Get entity pool statistics
     * @return String containing pool statistics for debugging
     */
    [[nodiscard]] std::string getPoolStats() const;

private:
    EventManager* eventManager;

    /** @brief Private constructor to enforce singleton pattern */
    EntityManager();

    /** @brief Private destructor to enforce singleton pattern */
    ~EntityManager();

    mutable std::mutex accessMutex;

    /** @brief Entity pool for efficient memory management */
    EntityPool entityPool_;

    /** @brief Destruction queue for deferred entity removal */
    DestructionQueue destructionQueue_;

    /** @brief Vector storing all loaded textures */
    std::vector<Texture *> textures;


    /** @brief helper used to set up entity variables */
    Entity* createEntityHelper(FloatPair position, FloatPair scaling,
                                int textureID, int clientId, __uint128_t id = 0);
};