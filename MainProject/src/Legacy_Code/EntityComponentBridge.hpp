#pragma once
#include "ComponentManager.hpp"
#include "ComponentSystems.hpp"
#include "ComponentTypes.hpp"
#include "../entity.h"
#include "../entity_id.h"

/**
 * @file EntityComponentBridge.hpp
 * @brief Bridge between existing Entity class and new component system
 *
 * This class provides seamless integration between the existing Entity-based
 * system and the new component-based system, allowing gradual migration
 * without breaking existing code.
 */

class EntityComponentBridge {
  public:
    /**
     * @brief Convert an existing Entity to use components
     * @param entityId The entity ID
     * @param entity The entity to convert
     */
    static void convertEntityToComponents(EntityID entityId,
                                          const Entity &entity);

    /**
     * @brief Convert components back to Entity data
     * @param entityId The entity ID
     * @param entity The entity to update
     */
    static void convertComponentsToEntity(EntityID entityId, Entity &entity);

    /**
     * @brief Create a new entity with components
     * @param entityId The entity ID
     * @param position Initial position
     * @param scaling Initial scaling
     * @param textureId Texture ID
     * @param enablePhysics Whether to enable physics
     * @param enableNetwork Whether to enable networking
     * @return True if successful
     */
    static bool createEntityWithComponents(
        EntityID entityId, const FloatPair &position = {0.0f, 0.0f},
        const FloatPair &scaling = {1.0f, 1.0f}, int textureId = -1,
        bool enablePhysics = false, bool enableNetwork = false);

    /**
     * @brief Add physics component to an entity
     * @param entityId The entity ID
     * @param mass Mass value
     * @param enableGravity Whether to enable gravity
     */
    static void addPhysicsComponent(EntityID entityId, float mass = 1.0f,
                                    bool enableGravity = false);

    /**
     * @brief Add network component to an entity
     * @param entityId The entity ID
     * @param ownerClientId Owner client ID
     * @param localOnly Whether entity is local only
     */
    static void addNetworkComponent(EntityID entityId, int ownerClientId = -1,
                                    bool localOnly = false);

    /**
     * @brief Add render component to an entity
     * @param entityId The entity ID
     * @param textureId Texture ID
     * @param visible Whether entity is visible
     */
    static void addRenderComponent(EntityID entityId, int textureId = -1,
                                   bool visible = true);

    /**
     * @brief Add transform component to an entity
     * @param entityId The entity ID
     * @param position Position
     * @param size Size
     * @param scaling Scaling
     */
    static void addTransformComponent(EntityID entityId,
                                      const FloatPair &position = {0.0f, 0.0f},
                                      const FloatPair &size = {1.0f, 1.0f},
                                      const FloatPair &scaling = {1.0f, 1.0f});

    /**
     * @brief Sync all components from entity data
     * @param entityId The entity ID
     * @param entity The entity to sync from
     */
    static void syncFromEntity(EntityID entityId, const Entity &entity);

    /**
     * @brief Sync all entity data from components
     * @param entityId The entity ID
     * @param entity The entity to sync to
     */
    static void syncToEntity(EntityID entityId, Entity &entity);

    /**
     * @brief Update entity using component systems
     * @param entityId The entity ID
     * @param deltaTime Time step
     */
    static void updateEntity(EntityID entityId, float deltaTime);

    /**
     * @brief Render entity using component systems
     * @param entityId The entity ID
     * @param renderer SDL renderer
     */
    static void renderEntity(EntityID entityId, SDL_Renderer *renderer);

    /**
     * @brief Check if entity uses components
     * @param entityId The entity ID
     * @return True if entity has components
     */
    static bool hasComponents(EntityID entityId);

    /**
     * @brief Get component count for entity
     * @param entityId The entity ID
     * @return Number of components
     */
    static size_t getComponentCount(EntityID entityId);

    /**
     * @brief Remove all components from entity
     * @param entityId The entity ID
     */
    static void removeAllComponents(EntityID entityId);

    /**
     * @brief Enable/disable physics for entity
     * @param entityId The entity ID
     * @param enabled Whether physics should be enabled
     */
    static void setPhysicsEnabled(EntityID entityId, bool enabled);

    /**
     * @brief Enable/disable networking for entity
     * @param entityId The entity ID
     * @param enabled Whether networking should be enabled
     */
    static void setNetworkEnabled(EntityID entityId, bool enabled);

    /**
     * @brief Set entity visibility
     * @param entityId The entity ID
     * @param visible Whether entity should be visible
     */
    static void setVisible(EntityID entityId, bool visible);

    /**
     * @brief Get entity position from components
     * @param entityId The entity ID
     * @return Position or default if not found
     */
    static FloatPair getPosition(EntityID entityId);

    /**
     * @brief Set entity position in components
     * @param entityId The entity ID
     * @param position New position
     */
    static void setPosition(EntityID entityId, const FloatPair &position);

    /**
     * @brief Get entity velocity from components
     * @param entityId The entity ID
     * @return Velocity or default if not found
     */
    static Velocity getVelocity(EntityID entityId);

    /**
     * @brief Set entity velocity in components
     * @param entityId The entity ID
     * @param velocity New velocity
     */
    static void setVelocity(EntityID entityId, const Velocity &velocity);

    /**
     * @brief Get statistics about component usage
     * @return String containing statistics
     */
    static std::string getStats();
};
