#pragma once
#include "ComponentTypes.hpp"
#include "../entity.h"
#include <map>
#include <mutex>
#include <vector>

/**
 * @file ComponentManager.hpp
 * @brief Component manager for handling component-based entity system
 *
 * This class manages components for entities using a property-centric approach
 * similar to M9, where components are stored in maps organized by component
 * type. This allows for efficient iteration over entities with specific
 * components.
 */

class ComponentManager {
  public:
    /**
     * @brief Get singleton instance
     */
    static ComponentManager &getInstance() {
        static ComponentManager instance;
        return instance;
    }

    // Delete copy constructor and assignment operator
    ComponentManager(const ComponentManager &) = delete;
    ComponentManager &operator=(const ComponentManager &) = delete;

    /**
     * @brief Initialize the component manager
     */
    void initialize();

    /**
     * @brief Cleanup resources
     */
    void shutdown();

    /**
     * @brief Add a component to an entity
     * @param entityId The entity ID
     * @param componentType The component type identifier
     * @param value The component value
     */
    void addComponent(EntityID entityId, const std::string &componentType,
                      ComponentValue value);

    /**
     * @brief Remove a component from an entity
     * @param entityId The entity ID
     * @param componentType The component type identifier
     */
    void removeComponent(EntityID entityId, const std::string &componentType);

    /**
     * @brief Check if an entity has a specific component
     * @param entityId The entity ID
     * @param componentType The component type identifier
     * @return True if the entity has the component
     */
    bool hasComponent(EntityID entityId,
                      const std::string &componentType) const;

    /**
     * @brief Get a component value for an entity
     * @tparam T The expected type of the component
     * @param entityId The entity ID
     * @param componentType The component type identifier
     * @return Reference to the component value
     */
    template <typename T>
    T &getComponent(EntityID entityId, const std::string &componentType) {
        std::lock_guard<std::mutex> lock(accessMutex_);
        return std::get<T>(componentValues_[componentType][entityId]);
    }

    /**
     * @brief Get a component value for an entity (const version)
     * @tparam T The expected type of the component
     * @param entityId The entity ID
     * @param componentType The component type identifier
     * @return Const reference to the component value
     */
    template <typename T>
    const T &getComponent(EntityID entityId,
                          const std::string &componentType) const {
        std::lock_guard<std::mutex> lock(accessMutex_);
        return std::get<T>(componentValues_.at(componentType).at(entityId));
    }

    /**
     * @brief Set a component value for an entity
     * @tparam T The type of the component
     * @param entityId The entity ID
     * @param componentType The component type identifier
     * @param value The new value
     */
    template <typename T>
    void setComponent(EntityID entityId, const std::string &componentType,
                      const T &value) {
        std::lock_guard<std::mutex> lock(accessMutex_);
        componentValues_[componentType][entityId] = value;
    }

    /**
     * @brief Get all entities that have a specific component
     * @param componentType The component type identifier
     * @return Vector of entity IDs that have the component
     */
    std::vector<EntityID>
    getEntitiesWithComponent(const std::string &componentType) const;

    /**
     * @brief Get all entities that have all specified components
     * @param componentTypes Vector of component type identifiers
     * @return Vector of entity IDs that have all components
     */
    std::vector<EntityID> getEntitiesWithComponents(
        const std::vector<std::string> &componentTypes) const;

    /**
     * @brief Remove all components for an entity
     * @param entityId The entity ID
     */
    void removeAllComponents(EntityID entityId);

    /**
     * @brief Get component count for an entity
     * @param entityId The entity ID
     * @return Number of components attached to the entity
     */
    size_t getComponentCount(EntityID entityId) const;

    /**
     * @brief Get all component types for an entity
     * @param entityId The entity ID
     * @return Vector of component type names
     */
    std::vector<std::string> getComponentTypes(EntityID entityId) const;

    /**
     * @brief Update all entities with physics components
     * @param deltaTime Time step for physics simulation
     */
    void updatePhysicsComponents(float deltaTime);

    /**
     * @brief Update all entities with custom update functions
     * @param deltaTime Time step for updates
     */
    void updateCustomComponents(float deltaTime);

    /**
     * @brief Render all entities with render components
     * @param renderer SDL renderer
     */
    void renderComponents(SDL_Renderer *renderer);

    /**
     * @brief Sync networked components
     */
    void syncNetworkComponents();

    /**
     * @brief Get statistics about the component system
     * @return String containing statistics
     */
    std::string getStats() const;

  private:
    ComponentManager() = default;
    ~ComponentManager() = default;

    mutable std::mutex accessMutex_;

    // Property-centric storage: component type -> entity ID -> component value
    std::map<std::string, std::map<EntityID, ComponentValue>> componentValues_;

    // Registry: component type -> list of entities that have this component
    std::map<std::string, std::vector<EntityID>> componentRegistry_;

    /**
     * @brief Update the registry when components are added/removed
     * @param entityId The entity ID
     * @param componentType The component type
     * @param add True to add to registry, false to remove
     */
    void updateRegistry(EntityID entityId, const std::string &componentType,
                        bool add);

    /**
     * @brief Get entity pointer by ID (helper for component updates)
     * @param entityId The entity ID
     * @return Pointer to entity or nullptr if not found
     */
    Entity *getEntityPtr(EntityID entityId) const;
};
