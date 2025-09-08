#pragma once
#include <vector>
#include <SDL3/SDL.h>
#include "structs.h"
#include "entity.h"

/** @brief Number of frames between animation updates for sprite sheet animations */
const int ANIMATION_DELAY = 50;

/**
 * @class EntityManager
 * @brief Singleton class that manages all game entities and textures
 * 
 * The EntityManager is responsible for creating, updating, rendering, and destroying
 * entities. It also handles texture loading and management. Uses singleton pattern
 * to ensure only one instance exists throughout the application.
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
    static EntityManager& getInstance() {
        static EntityManager instance;
        return instance;
    }

    /** @brief Deleted copy constructor to enforce singleton pattern */
    EntityManager(const EntityManager&) = delete;
    
    /** @brief Deleted assignment operator to enforce singleton pattern */
    EntityManager& operator=(const EntityManager&) = delete;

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
    int loadTexture(SDL_Renderer* renderer, const char* filePath);
    
    /**
     * @brief Retrieves a texture by its ID
     * @param textureID The ID of the texture to retrieve
     * @return Pointer to Texture struct, or nullptr if ID is invalid
     */
    Texture* getTexture(int textureID);
    
    /**
     * @brief Assigns a texture to an entity and updates its hitbox
     * @param entity The entity to assign the texture to
     * @param textureID The ID of the texture to assign
     */
    void setEntityTexture(Entity* entity, int textureID);

    /**
     * @brief Creates a new entity with specified parameters
     * @param position Initial position of the entity (default: {0,0})
     * @param scaling Initial scaling of the entity (default: {1,1})
     * @param textureID ID of texture to assign (default: -1 for no texture)
     * @return Pointer to the newly created entity
     */
    Entity* instantiateEntity(OrderedPair position = {0,0}, OrderedPair scaling = {1,1}, 
                              int textureID = -1, int framesInTexture = 1);

    /**
     * @brief Creates a new entity with scaled parameters based on current window size
     * @param basePosition Base position to scale
     * @param baseScaling Base scaling to apply
     * @param textureID ID of texture to assign
     * @return Pointer to the newly created entity
     */
    Entity* instantiateScaledEntity(OrderedPair basePosition, OrderedPair baseScaling, int textureID,
                                      int framesInTexture = 1);

    /**
     * @brief Updates all entities with physics and animation
     * @param deltaTime Time elapsed since last update in seconds
     */
    void updateEntities(float deltaTime);
    
    /**
     * @brief Renders all entities to the screen
     * @param renderer SDL renderer to use for drawing
     */
    void renderEntities(SDL_Renderer* renderer);
    
    /**
     * @brief Gets reference to the entities vector
     * @return Reference to the vector containing all entities
     */
    std::vector<Entity*>& getEntities() { return entities; }
    
private:
    /** @brief Private constructor to enforce singleton pattern */
    EntityManager();
    
    /** @brief Private destructor to enforce singleton pattern */
    ~EntityManager();

    /** @brief Vector storing all active entities */
    std::vector<Entity*> entities;

    /** @brief Vector storing all loaded textures */
    std::vector<Texture*> textures;
    
    /** @brief Counter for animation timing */
    int frameCounter;

    /**
     * @brief Adds an entity to the entities vector
     * @param entity Pointer to the entity to add
     */
    void addEntity(Entity* entity);
    
    /**
     * @brief Removes an entity from the entities vector
     * @param entity Pointer to the entity to remove
     * @return True if entity was found and removed, false otherwise
     */
    bool removeEntity(Entity* entity);
};