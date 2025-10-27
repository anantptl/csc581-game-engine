#pragma once
#include "../ComponentTypes.hpp"
#include "../entity_id.h"
#include <string>

// Forward declaration
class ComponentManager;
extern ComponentManager &componentManager;

/**
 * @file ComponentEntity.hpp
 * @brief Hybrid entity class that supports both traditional and component-based
 * approaches
 *
 * This class extends the existing Entity functionality to support components
 * while maintaining backward compatibility with the existing codebase.
 */

class ComponentEntity {
  public:
    /**
     * @brief Constructor
     * @param entityId The entity ID this component entity represents
     */
    explicit ComponentEntity(EntityID entityId);

    /**
     * @brief Destructor
     */
    ~ComponentEntity() = default;

    // Component management methods
    /**
     * @brief Add a component to this entity
     * @param componentType The component type identifier
     * @param value The component value
     */
    void addComponent(const std::string &componentType, ComponentValue value);

    /**
     * @brief Remove a component from this entity
     * @param componentType The component type identifier
     */
    void removeComponent(const std::string &componentType);

    /**
     * @brief Check if this entity has a specific component
     * @param componentType The component type identifier
     * @return True if the entity has the component
     */
    bool hasComponent(const std::string &componentType) const;

    /**
     * @brief Get a component value
     * @tparam T The expected type of the component
     * @param componentType The component type identifier
     * @return Reference to the component value
     */
    template <typename T> T &getComponent(const std::string &componentType);

    /**
     * @brief Get a component value (const version)
     * @tparam T The expected type of the component
     * @param componentType The component type identifier
     * @return Const reference to the component value
     */
    template <typename T>
    const T &getComponent(const std::string &componentType) const;

    /**
     * @brief Set a component value
     * @tparam T The type of the component
     * @param componentType The component type identifier
     * @param value The new value
     */
    template <typename T>
    void setComponent(const std::string &componentType, const T &value);

    /**
     * @brief Get the entity ID
     * @return The entity ID
     */
    EntityID getEntityId() const { return entityId_; }

    /**
     * @brief Get all component types for this entity
     * @return Vector of component type names
     */
    std::vector<std::string> getComponentTypes() const;

    /**
     * @brief Get component count
     * @return Number of components attached to this entity
     */
    size_t getComponentCount() const;

    // Convenience methods for common components
    /**
     * @brief Set position component
     * @param position The position value
     */
    void setPosition(const FloatPair &position);

    /**
     * @brief Get position component
     * @return The position value
     */
    FloatPair getPosition() const;

    /**
     * @brief Set velocity component
     * @param velocity The velocity value
     */
    void setVelocity(const Velocity &velocity);

    /**
     * @brief Get velocity component
     * @return The velocity value
     */
    Velocity getVelocity() const;

    /**
     * @brief Set physics component
     * @param physics The physics component data
     */
    void setPhysicsComponent(const PhysicsComponent &physics);

    /**
     * @brief Get physics component
     * @return The physics component data
     */
    PhysicsComponent getPhysicsComponent() const;

    /**
     * @brief Set network component
     * @param network The network component data
     */
    void setNetworkComponent(const NetworkComponent &network);

    /**
     * @brief Get network component
     * @return The network component data
     */
    NetworkComponent getNetworkComponent() const;

    /**
     * @brief Set render component
     * @param render The render component data
     */
    void setRenderComponent(const RenderComponent &render);

    /**
     * @brief Get render component
     * @return The render component data
     */
    RenderComponent getRenderComponent() const;

    /**
     * @brief Set transform component
     * @param transform The transform component data
     */
    void setTransformComponent(const TransformComponent &transform);

    /**
     * @brief Get transform component
     * @return The transform component data
     */
    TransformComponent getTransformComponent() const;

    /**
     * @brief Enable physics for this entity
     * @param enabled Whether physics should be enabled
     */
    void setPhysicsEnabled(bool enabled);

    /**
     * @brief Check if physics is enabled
     * @return True if physics is enabled
     */
    bool isPhysicsEnabled() const;

    /**
     * @brief Enable networking for this entity
     * @param enabled Whether networking should be enabled
     */
    void setNetworkEnabled(bool enabled);

    /**
     * @brief Check if networking is enabled
     * @return True if networking is enabled
     */
    bool isNetworkEnabled() const;

    /**
     * @brief Set visibility
     * @param visible Whether the entity should be visible
     */
    void setVisible(bool visible);

    /**
     * @brief Check if entity is visible
     * @return True if entity is visible
     */
    bool isVisible() const;

  private:
    EntityID entityId_;
};
