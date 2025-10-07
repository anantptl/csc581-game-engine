// this file was restructred from a file that had minor AI assistance

#pragma once
#include "ServerDestructionQueue.h"
#include "../entity.h"
#include "../entity_pool.h"
#include "../structs.h"
#include <SDL3/SDL.h>
#include <string>
#include <vector>

/** @brief Number of frames between animation updates for sprite sheet
 * animations */
const int ANIMATION_DELAY = 50;

/**
 * @class ServerEntityManager
 * @brief Singleton class that manages all game entities and textures with
 * index-based system
 *
 * The ServerEntityManager is responsible for creating, updating, rendering, and
 * destroying entities using an index-based system with memory pooling and
 * deferred destruction. It also handles texture loading and management. Uses
 * singleton pattern to ensure only one instance exists throughout the
 * application.
 */
class ServerEntityManager {
  public:
    /**
     * @brief Gets the singleton instance of ServerEntityManager
     * @return Reference to the ServerEntityManager instance
     *
     * Creates and returns the single instance of ServerEntityManager.
     * Should be called after init() to ensure proper initialization.
     */
    static ServerEntityManager &getInstance() {
        static ServerEntityManager instance;
        return instance;
    }

    /** @brief Deleted copy constructor to enforce singleton pattern */
    ServerEntityManager(const ServerEntityManager &) = delete;

    /** @brief Deleted assignment operator to enforce singleton pattern */
    ServerEntityManager &operator=(const ServerEntityManager &) = delete;

    /**
     * @brief Initializes the ServerEntityManager with capacity limits
     * @param entityCap Maximum number of entities to pre-allocate space for
     * @param textureCap Maximum number of textures to pre-allocate space for
     */
    void init(int entityCap, int textureCap);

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
    EntityID createEntity(OrderedPair position = {0.0f, 0.0f},
                          OrderedPair scaling = {1.0f, 1.0f},
                          int textureID = -1, int clientId = -1);

    EntityID createEntity(ShapeType shapeType = SHAPE_POLYGON,
                          OrderedPair position = {0.0f, 0.0f},
                          OrderedPair scaling = {1.0f, 1.0f},
                          int textureID = -1, float mass = 1.0f,
                          float rotation = 0.0f,
                          std::vector<SDL_FPoint> points = {});

    EntityID createEntity(ShapeType shapeType = SHAPE_CIRCLE,
                          OrderedPair position = {0.0f, 0.0f},
                          OrderedPair scaling = {1.0f, 1.0f},
                          int textureID = -1, float mass = 1.0f,
                          float rotation = 0.0f, float radius = 0.0f);

    EntityID createEntity(ShapeType shapeType = SHAPE_ELLIPSE,
                          OrderedPair position = {0.0f, 0.0f},
                          OrderedPair scaling = {1.0f, 1.0f},
                          int textureID = -1, float mass = 1.0f,
                          float rotation = 0.0f, float width = 0,
                          float height = 0);

    /**
     * @brief
     */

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
     *
     * @param renderer
     */
    void renderDebug(SDL_Renderer *renderer);

    /**
     * @brief Gets all active EntityIDs (for iteration)
     * @return Vector of all active EntityIDs
     */
    [[nodiscard]] std::vector<EntityID> getActiveEntities() const;

    /**
     * @brief Get entity pool statistics
     * @return String containing pool statistics for debugging
     */
    [[nodiscard]] std::string getPoolStats() const;

  private:
    /** @brief Private constructor to enforce singleton pattern */
    ServerEntityManager();

    /** @brief Private destructor to enforce singleton pattern */
    ~ServerEntityManager();

    mutable std::mutex accessMutex;

    /** @brief Entity pool for efficient memory management */
    EntityPool entityPool_;

    /** @brief Destruction queue for deferred entity removal */
    ServerDestructionQueue destructionQueue_;

    /** @brief Vector storing all loaded textures */
    std::vector<Texture *> textures;

    /** @brief Counter for animation timing */
    int frameCounter;

    /** @brief helper used to set up entity variables */
    EntityID createEntityHelper(OrderedPair position, OrderedPair scaling,
                                int textureID);
};