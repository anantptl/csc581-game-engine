#pragma once
#include "ComponentManager.hpp"
#include "../ComponentTypes.hpp"
#include "../entity.h"
#include <SDL3/SDL.h>
#include <vector>

/**
 * @file ComponentSystems.hpp
 * @brief System classes for processing components
 *
 * These classes handle the processing of specific component types,
 * following the ECS pattern where systems operate on entities with
 * specific component combinations.
 */

/**
 * @class PhysicsSystem
 * @brief System for processing physics components
 */
class PhysicsSystem {
  public:
    /**
     * @brief Update all entities with physics components
     * @param deltaTime Time step for physics simulation
     */
    static void update(float deltaTime);

    /**
     * @brief Apply gravity to entities with gravity components
     * @param deltaTime Time step
     */
    static void applyGravity(float deltaTime);

    /**
     * @brief Integrate forces for physics entities
     * @param deltaTime Time step
     */
    static void integrateForces(float deltaTime);

    /**
     * @brief Handle collisions between physics entities
     * @param deltaTime Time step
     */
    static void handleCollisions(float deltaTime);

    /**
     * @brief Update physics component from entity data
     * @param entityId The entity ID
     * @param entity The entity to sync from
     */
    static void syncFromEntity(EntityID entityId, const Entity &entity);

    /**
     * @brief Update entity data from physics component
     * @param entityId The entity ID
     * @param entity The entity to sync to
     */
    static void syncToEntity(EntityID entityId, Entity &entity);

  private:
    /**
     * @brief Get all entities with physics components
     * @return Vector of entity IDs
     */
    static std::vector<EntityID> getPhysicsEntities();
};

/**
 * @class NetworkSystem
 * @brief System for processing network components
 */
class NetworkSystem {
  public:
    /**
     * @brief Update all networked entities
     * @param deltaTime Time step
     */
    static void update(float deltaTime);

    /**
     * @brief Send entity state to network
     * @param entityId The entity ID
     */
    static void sendEntityState(EntityID entityId);

    /**
     * @brief Receive entity state from network
     * @param entityId The entity ID
     * @param data Network data
     */
    static void receiveEntityState(EntityID entityId,
                                   const std::vector<uint8_t> &data);

    /**
     * @brief Sync network component from entity data
     * @param entityId The entity ID
     * @param entity The entity to sync from
     */
    static void syncFromEntity(EntityID entityId, const Entity &entity);

    /**
     * @brief Sync entity data from network component
     * @param entityId The entity ID
     * @param entity The entity to sync to
     */
    static void syncToEntity(EntityID entityId, Entity &entity);

    /**
     * @brief Mark entity for network sync
     * @param entityId The entity ID
     */
    static void markForSync(EntityID entityId);

    /**
     * @brief Process pending network operations
     */
    static void processPendingOperations();

  private:
    /**
     * @brief Get all networked entities
     * @return Vector of entity IDs
     */
    static std::vector<EntityID> getNetworkedEntities();
};

/**
 * @class RenderSystem
 * @brief System for processing render components
 */
class RenderSystem {
  public:
    /**
     * @brief Render all visible entities
     * @param renderer SDL renderer
     */
    static void render(SDL_Renderer *renderer);

    /**
     * @brief Render debug information for entities
     * @param renderer SDL renderer
     */
    static void renderDebug(SDL_Renderer *renderer);

    /**
     * @brief Update animation frames for entities
     * @param deltaTime Time step
     */
    static void updateAnimations(float deltaTime);

    /**
     * @brief Sync render component from entity data
     * @param entityId The entity ID
     * @param entity The entity to sync from
     */
    static void syncFromEntity(EntityID entityId, const Entity &entity);

    /**
     * @brief Sync entity data from render component
     * @param entityId The entity ID
     * @param entity The entity to sync to
     */
    static void syncToEntity(EntityID entityId, Entity &entity);

  private:
    /**
     * @brief Get all visible entities
     * @return Vector of entity IDs
     */
    static std::vector<EntityID> getVisibleEntities();

    /**
     * @brief Render a single entity
     * @param renderer SDL renderer
     * @param entityId The entity ID
     */
    static void renderEntity(SDL_Renderer *renderer, EntityID entityId);
};

/**
 * @class TransformSystem
 * @brief System for processing transform components
 */
class TransformSystem {
  public:
    /**
     * @brief Update all transform components
     * @param deltaTime Time step
     */
    static void update(float deltaTime);

    /**
     * @brief Update hitbox from position and size
     * @param entityId The entity ID
     */
    static void updateHitbox(EntityID entityId);

    /**
     * @brief Sync transform component from entity data
     * @param entityId The entity ID
     * @param entity The entity to sync from
     */
    static void syncFromEntity(EntityID entityId, const Entity &entity);

    /**
     * @brief Sync entity data from transform component
     * @param entityId The entity ID
     * @param entity The entity to sync to
     */
    static void syncToEntity(EntityID entityId, Entity &entity);

  private:
    /**
     * @brief Get all entities with transform components
     * @return Vector of entity IDs
     */
    static std::vector<EntityID> getTransformEntities();
};

/**
 * @class ComponentSystemManager
 * @brief Manager for all component systems
 */
class ComponentSystemManager {
  public:
    /**
     * @brief Initialize all systems
     */
    static void initialize();

    /**
     * @brief Shutdown all systems
     */
    static void shutdown();

    /**
     * @brief Update all systems
     * @param deltaTime Time step
     */
    static void update(float deltaTime);

    /**
     * @brief Render all systems
     * @param renderer SDL renderer
     */
    static void render(SDL_Renderer *renderer);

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
};
