#include "../ComponentEntity.hpp"
#include "../ComponentManager.hpp"

// External reference
extern ComponentManager &componentManager;

ComponentEntity::ComponentEntity(EntityID entityId) : entityId_(entityId) {}

// Template function implementations
template <typename T>
T &ComponentEntity::getComponent(const std::string &componentType) {
    return componentManager.getComponent<T>(entityId_, componentType);
}

template <typename T>
const T &ComponentEntity::getComponent(const std::string &componentType) const {
    return componentManager.getComponent<T>(entityId_, componentType);
}

template <typename T>
void ComponentEntity::setComponent(const std::string &componentType,
                                   const T &value) {
    componentManager.setComponent(entityId_, componentType, value);
}

// Explicit template instantiations for commonly used types
template void ComponentEntity::setComponent<bool>(const std::string &,
                                                  const bool &);
template void ComponentEntity::setComponent<int>(const std::string &,
                                                 const int &);
template void ComponentEntity::setComponent<float>(const std::string &,
                                                   const float &);
template void ComponentEntity::setComponent<FloatPair>(const std::string &,
                                                       const FloatPair &);
template void ComponentEntity::setComponent<Velocity>(const std::string &,
                                                      const Velocity &);
template void ComponentEntity::setComponent<SDL_Color>(const std::string &,
                                                       const SDL_Color &);
template void ComponentEntity::setComponent<SDL_FRect>(const std::string &,
                                                       const SDL_FRect &);
template void ComponentEntity::setComponent<EntityID>(const std::string &,
                                                      const EntityID &);
template void
ComponentEntity::setComponent<PhysicsComponent>(const std::string &,
                                                const PhysicsComponent &);

template bool &ComponentEntity::getComponent<bool>(const std::string &);
template int &ComponentEntity::getComponent<int>(const std::string &);
template float &ComponentEntity::getComponent<float>(const std::string &);
template FloatPair &
ComponentEntity::getComponent<FloatPair>(const std::string &);
template Velocity &ComponentEntity::getComponent<Velocity>(const std::string &);
template SDL_Color &
ComponentEntity::getComponent<SDL_Color>(const std::string &);
template SDL_FRect &
ComponentEntity::getComponent<SDL_FRect>(const std::string &);
template EntityID &ComponentEntity::getComponent<EntityID>(const std::string &);
template PhysicsComponent &
ComponentEntity::getComponent<PhysicsComponent>(const std::string &);

template const bool &
ComponentEntity::getComponent<bool>(const std::string &) const;
template const int &
ComponentEntity::getComponent<int>(const std::string &) const;
template const float &
ComponentEntity::getComponent<float>(const std::string &) const;
template const FloatPair &
ComponentEntity::getComponent<FloatPair>(const std::string &) const;
template const Velocity &
ComponentEntity::getComponent<Velocity>(const std::string &) const;
template const SDL_Color &
ComponentEntity::getComponent<SDL_Color>(const std::string &) const;
template const SDL_FRect &
ComponentEntity::getComponent<SDL_FRect>(const std::string &) const;
template const EntityID &
ComponentEntity::getComponent<EntityID>(const std::string &) const;
template const PhysicsComponent &
ComponentEntity::getComponent<PhysicsComponent>(const std::string &) const;

void ComponentEntity::addComponent(const std::string &componentType,
                                   ComponentValue value) {
    componentManager.addComponent(entityId_, componentType, value);
}

void ComponentEntity::removeComponent(const std::string &componentType) {
    componentManager.removeComponent(entityId_, componentType);
}

bool ComponentEntity::hasComponent(const std::string &componentType) const {
    return componentManager.hasComponent(entityId_, componentType);
}

std::vector<std::string> ComponentEntity::getComponentTypes() const {
    return componentManager.getComponentTypes(entityId_);
}

size_t ComponentEntity::getComponentCount() const {
    return componentManager.getComponentCount(entityId_);
}

void ComponentEntity::setPosition(const FloatPair &position) {
    setComponent(ComponentType::POSITION, position);
}

FloatPair ComponentEntity::getPosition() const {
    if (hasComponent(ComponentType::POSITION)) {
        return getComponent<FloatPair>(ComponentType::POSITION);
    }
    return {0.0f, 0.0f};
}

void ComponentEntity::setVelocity(const Velocity &velocity) {
    setComponent(ComponentType::VELOCITY, velocity);
}

Velocity ComponentEntity::getVelocity() const {
    if (hasComponent(ComponentType::VELOCITY)) {
        return getComponent<Velocity>(ComponentType::VELOCITY);
    }
    return {{0.0f, 0.0f}, 0.0f};
}

void ComponentEntity::setPhysicsComponent(const PhysicsComponent &physics) {
    setComponent(ComponentType::PHYSICS, physics);
    setComponent(ComponentType::MASS, physics.mass);
    setComponent(ComponentType::INERTIA, physics.inertia);
    setComponent(ComponentType::RESTITUTION, physics.restitution);
    setComponent(ComponentType::STATIC_FRICTION, physics.staticFriction);
    setComponent(ComponentType::DYNAMIC_FRICTION, physics.dynamicFriction);
    setComponent(ComponentType::GRAVITY_APPLIED, physics.gravityApplied);
    setComponent(ComponentType::GROUNDED, physics.grounded);
}

PhysicsComponent ComponentEntity::getPhysicsComponent() const {
    PhysicsComponent physics;
    if (hasComponent(ComponentType::PHYSICS)) {
        physics = getComponent<PhysicsComponent>(ComponentType::PHYSICS);
    }
    if (hasComponent(ComponentType::MASS)) {
        physics.mass = getComponent<float>(ComponentType::MASS);
    }
    if (hasComponent(ComponentType::INERTIA)) {
        physics.inertia = getComponent<float>(ComponentType::INERTIA);
    }
    if (hasComponent(ComponentType::RESTITUTION)) {
        physics.restitution = getComponent<float>(ComponentType::RESTITUTION);
    }
    if (hasComponent(ComponentType::STATIC_FRICTION)) {
        physics.staticFriction =
            getComponent<float>(ComponentType::STATIC_FRICTION);
    }
    if (hasComponent(ComponentType::DYNAMIC_FRICTION)) {
        physics.dynamicFriction =
            getComponent<float>(ComponentType::DYNAMIC_FRICTION);
    }
    if (hasComponent(ComponentType::GRAVITY_APPLIED)) {
        physics.gravityApplied =
            getComponent<bool>(ComponentType::GRAVITY_APPLIED);
    }
    if (hasComponent(ComponentType::GROUNDED)) {
        physics.grounded = getComponent<bool>(ComponentType::GROUNDED);
    }
    return physics;
}

void ComponentEntity::setNetworkComponent(const NetworkComponent &network) {
    setComponent(ComponentType::NETWORKED, network.networked);
    setComponent(ComponentType::OWNER_CLIENT_ID, network.ownerClientId);
    setComponent(ComponentType::LOCAL_ONLY, network.localOnly);
    setComponent(ComponentType::NETWORK_ID, network.networkId);
}

NetworkComponent ComponentEntity::getNetworkComponent() const {
    NetworkComponent network;
    if (hasComponent(ComponentType::NETWORKED)) {
        network.networked = getComponent<bool>(ComponentType::NETWORKED);
    }
    if (hasComponent(ComponentType::OWNER_CLIENT_ID)) {
        network.ownerClientId =
            getComponent<int>(ComponentType::OWNER_CLIENT_ID);
    }
    if (hasComponent(ComponentType::LOCAL_ONLY)) {
        network.localOnly = getComponent<bool>(ComponentType::LOCAL_ONLY);
    }
    if (hasComponent(ComponentType::NETWORK_ID)) {
        network.networkId = getComponent<EntityID>(ComponentType::NETWORK_ID);
    }
    return network;
}

void ComponentEntity::setRenderComponent(const RenderComponent &render) {
    setComponent(ComponentType::VISIBLE, render.visible);
    setComponent(ComponentType::TEXTURE_ID, render.textureId);
    setComponent(ComponentType::COLOR, render.color);
    setComponent(ComponentType::CURRENT_FRAME, render.currentFrame);
}

RenderComponent ComponentEntity::getRenderComponent() const {
    RenderComponent render;
    if (hasComponent(ComponentType::VISIBLE)) {
        render.visible = getComponent<bool>(ComponentType::VISIBLE);
    }
    if (hasComponent(ComponentType::TEXTURE_ID)) {
        render.textureId = getComponent<int>(ComponentType::TEXTURE_ID);
    }
    if (hasComponent(ComponentType::COLOR)) {
        render.color = getComponent<SDL_Color>(ComponentType::COLOR);
    }
    if (hasComponent(ComponentType::CURRENT_FRAME)) {
        render.currentFrame = getComponent<int>(ComponentType::CURRENT_FRAME);
    }
    return render;
}

void ComponentEntity::setTransformComponent(
    const TransformComponent &transform) {
    setComponent(ComponentType::POSITION, transform.position);
    setComponent(ComponentType::SIZE, transform.size);
    setComponent(ComponentType::SCALING, transform.scaling);
    setComponent(ComponentType::ROTATION, transform.rotation);
    setComponent(ComponentType::HITBOX, transform.hitbox);
}

TransformComponent ComponentEntity::getTransformComponent() const {
    TransformComponent transform;
    if (hasComponent(ComponentType::POSITION)) {
        transform.position = getComponent<FloatPair>(ComponentType::POSITION);
    }
    if (hasComponent(ComponentType::SIZE)) {
        transform.size = getComponent<FloatPair>(ComponentType::SIZE);
    }
    if (hasComponent(ComponentType::SCALING)) {
        transform.scaling = getComponent<FloatPair>(ComponentType::SCALING);
    }
    if (hasComponent(ComponentType::ROTATION)) {
        transform.rotation = getComponent<float>(ComponentType::ROTATION);
    }
    if (hasComponent(ComponentType::HITBOX)) {
        transform.hitbox = getComponent<SDL_FRect>(ComponentType::HITBOX);
    }
    return transform;
}

void ComponentEntity::setPhysicsEnabled(bool enabled) {
    setComponent(ComponentType::PHYSICS, enabled);
}

bool ComponentEntity::isPhysicsEnabled() const {
    if (hasComponent(ComponentType::PHYSICS)) {
        return getComponent<bool>(ComponentType::PHYSICS);
    }
    return false;
}

void ComponentEntity::setNetworkEnabled(bool enabled) {
    setComponent(ComponentType::NETWORKED, enabled);
}

bool ComponentEntity::isNetworkEnabled() const {
    if (hasComponent(ComponentType::NETWORKED)) {
        return getComponent<bool>(ComponentType::NETWORKED);
    }
    return false;
}

void ComponentEntity::setVisible(bool visible) {
    setComponent(ComponentType::VISIBLE, visible);
}

bool ComponentEntity::isVisible() const {
    if (hasComponent(ComponentType::VISIBLE)) {
        return getComponent<bool>(ComponentType::VISIBLE);
    }
    return true; // Default to visible
}
