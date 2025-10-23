#include "ComponentManager.hpp"
#include "Client_Files/entity_manager.h"
#include "physics.h"
#include <algorithm>

ComponentManager &componentManager = ComponentManager::getInstance();

// Global entity manager reference for component system
EntityManager &entityManager = EntityManager::getInstance();

void ComponentManager::initialize() {
    std::lock_guard<std::mutex> lock(accessMutex_);
    componentValues_.clear();
    componentRegistry_.clear();
}

void ComponentManager::shutdown() {
    std::lock_guard<std::mutex> lock(accessMutex_);
    componentValues_.clear();
    componentRegistry_.clear();
}

void ComponentManager::addComponent(EntityID entityId,
                                    const std::string &componentType,
                                    ComponentValue value) {
    std::lock_guard<std::mutex> lock(accessMutex_);
    componentValues_[componentType][entityId] = value;
    updateRegistry(entityId, componentType, true);
}

void ComponentManager::removeComponent(EntityID entityId,
                                       const std::string &componentType) {
    std::lock_guard<std::mutex> lock(accessMutex_);
    auto componentMapIt = componentValues_.find(componentType);
    if (componentMapIt != componentValues_.end()) {
        componentMapIt->second.erase(entityId);
        if (componentMapIt->second.empty()) {
            componentValues_.erase(componentMapIt);
        }
    }
    updateRegistry(entityId, componentType, false);
}

bool ComponentManager::hasComponent(EntityID entityId,
                                    const std::string &componentType) const {
    std::lock_guard<std::mutex> lock(accessMutex_);
    auto componentMapIt = componentValues_.find(componentType);
    if (componentMapIt == componentValues_.end()) {
        return false;
    }
    return componentMapIt->second.find(entityId) !=
           componentMapIt->second.end();
}

std::vector<EntityID> ComponentManager::getEntitiesWithComponent(
    const std::string &componentType) const {
    std::lock_guard<std::mutex> lock(accessMutex_);
    auto registryIt = componentRegistry_.find(componentType);
    if (registryIt != componentRegistry_.end()) {
        return registryIt->second;
    }
    return {};
}

std::vector<EntityID> ComponentManager::getEntitiesWithComponents(
    const std::vector<std::string> &componentTypes) const {
    std::lock_guard<std::mutex> lock(accessMutex_);

    if (componentTypes.empty()) {
        return {};
    }

    // Start with entities that have the first component type
    auto firstComponentEntities = getEntitiesWithComponent(componentTypes[0]);
    std::vector<EntityID> result;

    // Check each entity to see if it has all required components
    for (EntityID entityId : firstComponentEntities) {
        bool hasAllComponents = true;
        for (size_t i = 1; i < componentTypes.size(); ++i) {
            if (!hasComponent(entityId, componentTypes[i])) {
                hasAllComponents = false;
                break;
            }
        }
        if (hasAllComponents) {
            result.push_back(entityId);
        }
    }

    return result;
}

void ComponentManager::removeAllComponents(EntityID entityId) {
    std::lock_guard<std::mutex> lock(accessMutex_);

    // Collect all component types for this entity
    std::vector<std::string> componentTypes;
    for (const auto &componentPair : componentValues_) {
        if (componentPair.second.find(entityId) != componentPair.second.end()) {
            componentTypes.push_back(componentPair.first);
        }
    }

    // Remove each component
    for (const std::string &componentType : componentTypes) {
        removeComponent(entityId, componentType);
    }
}

size_t ComponentManager::getComponentCount(EntityID entityId) const {
    std::lock_guard<std::mutex> lock(accessMutex_);
    size_t count = 0;
    for (const auto &componentPair : componentValues_) {
        if (componentPair.second.find(entityId) != componentPair.second.end()) {
            count++;
        }
    }
    return count;
}

std::vector<std::string>
ComponentManager::getComponentTypes(EntityID entityId) const {
    std::lock_guard<std::mutex> lock(accessMutex_);
    std::vector<std::string> types;
    for (const auto &componentPair : componentValues_) {
        if (componentPair.second.find(entityId) != componentPair.second.end()) {
            types.push_back(componentPair.first);
        }
    }
    return types;
}

void ComponentManager::updatePhysicsComponents(float deltaTime) {
    // Get all entities with physics components
    auto physicsEntities = getEntitiesWithComponent(ComponentType::PHYSICS);

    for (EntityID entityId : physicsEntities) {
        Entity *entity = getEntityPtr(entityId);
        if (!entity)
            continue;

        // Apply physics updates using existing Physics class
        if (hasComponent(entityId, ComponentType::GRAVITY_APPLIED)) {
            bool gravityApplied =
                getComponent<bool>(entityId, ComponentType::GRAVITY_APPLIED);
            if (gravityApplied) {
                Physics::applyGravity(*entity, deltaTime);
            }
        }

        // Note: integrateForces is not implemented in the current Physics class
        // This would be where physics integration would happen
    }
}

void ComponentManager::updateCustomComponents(float deltaTime) {
    // Get all entities with custom update functions
    auto updateEntities =
        getEntitiesWithComponent(ComponentType::UPDATE_FUNCTION);

    for (EntityID entityId : updateEntities) {
        Entity *entity = getEntityPtr(entityId);
        if (!entity)
            continue;

        auto &updateFunc = getComponent<std::function<void(Entity &, float)>>(
            entityId, ComponentType::UPDATE_FUNCTION);
        updateFunc(*entity, deltaTime);
    }
}

void ComponentManager::renderComponents(SDL_Renderer *renderer) {
    // Get all entities with render components
    auto renderEntities = getEntitiesWithComponent(ComponentType::VISIBLE);

    for (EntityID entityId : renderEntities) {
        Entity *entity = getEntityPtr(entityId);
        if (!entity)
            continue;

        bool visible = getComponent<bool>(entityId, ComponentType::VISIBLE);
        if (!visible)
            continue;

        // Use existing entity rendering logic
        // This will be integrated with the existing EntityManager rendering
    }
}

void ComponentManager::syncNetworkComponents() {
    // Get all networked entities
    auto networkedEntities = getEntitiesWithComponent(ComponentType::NETWORKED);

    for (EntityID entityId : networkedEntities) {
        bool networked = getComponent<bool>(entityId, ComponentType::NETWORKED);
        if (!networked)
            continue;

        // Mark for network sync if needed
        setComponent(entityId, ComponentType::NETWORKED, true);
    }
}

std::string ComponentManager::getStats() const {
    std::lock_guard<std::mutex> lock(accessMutex_);

    std::string stats = "Component Manager Statistics:\n";
    stats +=
        "Total component types: " + std::to_string(componentValues_.size()) +
        "\n";

    size_t totalComponents = 0;
    for (const auto &componentPair : componentValues_) {
        totalComponents += componentPair.second.size();
        stats += "  " + componentPair.first + ": " +
                 std::to_string(componentPair.second.size()) + " entities\n";
    }

    stats += "Total components: " + std::to_string(totalComponents) + "\n";
    return stats;
}

void ComponentManager::updateRegistry(EntityID entityId,
                                      const std::string &componentType,
                                      bool add) {
    auto registryIt = componentRegistry_.find(componentType);
    if (registryIt == componentRegistry_.end()) {
        componentRegistry_[componentType] = std::vector<EntityID>();
        registryIt = componentRegistry_.find(componentType);
    }

    auto &entityList = registryIt->second;
    auto entityIt = std::find(entityList.begin(), entityList.end(), entityId);

    if (add && entityIt == entityList.end()) {
        entityList.push_back(entityId);
    } else if (!add && entityIt != entityList.end()) {
        entityList.erase(entityIt);
    }
}

Entity *ComponentManager::getEntityPtr(EntityID entityId) const {
    // Use existing EntityManager to get entity pointer
    extern EntityManager &entityManager;
    return entityManager.getEntity(entityId);
}
