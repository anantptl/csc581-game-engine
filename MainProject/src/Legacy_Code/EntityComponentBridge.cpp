#include "../EntityComponentBridge.hpp"
#include "../Client_Files/entity_manager.h"
#include "ComponentManager.hpp"
#include <iostream>

// External references
extern EntityManager &entityManager;
extern ComponentManager &componentManager;

void EntityComponentBridge::convertEntityToComponents(EntityID entityId,
                                                      const Entity &entity) {
    // Convert transform data
    if (entity.position) {
        componentManager.setComponent(entityId, ComponentType::POSITION,
                                      *entity.position);
    }
    if (entity.size) {
        componentManager.setComponent(entityId, ComponentType::SIZE,
                                      *entity.size);
    }
    if (entity.scaling) {
        componentManager.setComponent(entityId, ComponentType::SCALING,
                                      *entity.scaling);
    }
    componentManager.setComponent(entityId, ComponentType::ROTATION,
                                  entity.rotation);
    componentManager.setComponent(entityId, ComponentType::HITBOX,
                                  entity.hitbox);

    // Convert physics data
    if (entity.physicsApplied) {
        componentManager.setComponent(entityId, ComponentType::PHYSICS, true);
        componentManager.setComponent(entityId, ComponentType::MASS,
                                      entity.mass);
        componentManager.setComponent(entityId, ComponentType::INERTIA,
                                      entity.inertia);
        componentManager.setComponent(entityId, ComponentType::RESTITUTION,
                                      entity.restitution);
        componentManager.setComponent(entityId, ComponentType::STATIC_FRICTION,
                                      entity.staticFriction);
        componentManager.setComponent(entityId, ComponentType::DYNAMIC_FRICTION,
                                      entity.dynamicFriction);
        componentManager.setComponent(entityId, ComponentType::GRAVITY_APPLIED,
                                      entity.gravityApplied);
        componentManager.setComponent(entityId, ComponentType::GROUNDED,
                                      entity.grounded);
    }

    // Convert network data
    componentManager.setComponent(entityId, ComponentType::NETWORKED,
                                  !entity.localOnly);
    componentManager.setComponent(entityId, ComponentType::OWNER_CLIENT_ID,
                                  entity.ownerClientId);
    componentManager.setComponent(entityId, ComponentType::LOCAL_ONLY,
                                  entity.localOnly);

    // Convert render data
    componentManager.setComponent(entityId, ComponentType::VISIBLE,
                                  entity.isActive);
    componentManager.setComponent(entityId, ComponentType::TEXTURE_ID,
                                  entity.textureID);
    componentManager.setComponent(entityId, ComponentType::CURRENT_FRAME,
                                  entity.currentFrame);

    // Convert shape data
    componentManager.setComponent(entityId, ComponentType::SHAPE, entity.shape);
    if (entity.shape == SHAPE_CIRCLE) {
        componentManager.setComponent(entityId, ComponentType::RADIUS,
                                      entity.radius);
    }
    if (entity.shape == SHAPE_ELLIPSE) {
        componentManager.setComponent(entityId, ComponentType::SIZE,
                                      FloatPair{entity.width, entity.height});
    }
    if (entity.shape == SHAPE_POLYGON && !entity.vertices.empty()) {
        componentManager.setComponent(entityId, ComponentType::VERTICES,
                                      entity.vertices);
    }
}

void EntityComponentBridge::convertComponentsToEntity(EntityID entityId,
                                                      Entity &entity) {
    // Convert transform data
    if (componentManager.hasComponent(entityId, ComponentType::POSITION)) {
        if (!entity.position) {
            entity.position = std::make_unique<FloatPair>();
        }
        *entity.position = componentManager.getComponent<FloatPair>(
            entityId, ComponentType::POSITION);
    }
    if (componentManager.hasComponent(entityId, ComponentType::SIZE)) {
        if (!entity.size) {
            entity.size = std::make_unique<FloatPair>();
        }
        *entity.size = componentManager.getComponent<FloatPair>(
            entityId, ComponentType::SIZE);
    }
    if (componentManager.hasComponent(entityId, ComponentType::SCALING)) {
        if (!entity.scaling) {
            entity.scaling = std::make_unique<FloatPair>();
        }
        *entity.scaling = componentManager.getComponent<FloatPair>(
            entityId, ComponentType::SCALING);
    }
    if (componentManager.hasComponent(entityId, ComponentType::ROTATION)) {
        entity.rotation = componentManager.getComponent<float>(
            entityId, ComponentType::ROTATION);
    }
    if (componentManager.hasComponent(entityId, ComponentType::HITBOX)) {
        entity.hitbox = componentManager.getComponent<SDL_FRect>(
            entityId, ComponentType::HITBOX);
    }

    // Convert physics data
    if (componentManager.hasComponent(entityId, ComponentType::PHYSICS)) {
        entity.physicsApplied = componentManager.getComponent<bool>(
            entityId, ComponentType::PHYSICS);
    }
    if (componentManager.hasComponent(entityId, ComponentType::MASS)) {
        entity.mass =
            componentManager.getComponent<float>(entityId, ComponentType::MASS);
    }
    if (componentManager.hasComponent(entityId, ComponentType::INERTIA)) {
        entity.inertia = componentManager.getComponent<float>(
            entityId, ComponentType::INERTIA);
    }
    if (componentManager.hasComponent(entityId, ComponentType::RESTITUTION)) {
        entity.restitution = componentManager.getComponent<float>(
            entityId, ComponentType::RESTITUTION);
    }
    if (componentManager.hasComponent(entityId,
                                      ComponentType::STATIC_FRICTION)) {
        entity.staticFriction = componentManager.getComponent<float>(
            entityId, ComponentType::STATIC_FRICTION);
    }
    if (componentManager.hasComponent(entityId,
                                      ComponentType::DYNAMIC_FRICTION)) {
        entity.dynamicFriction = componentManager.getComponent<float>(
            entityId, ComponentType::DYNAMIC_FRICTION);
    }
    if (componentManager.hasComponent(entityId,
                                      ComponentType::GRAVITY_APPLIED)) {
        entity.gravityApplied = componentManager.getComponent<bool>(
            entityId, ComponentType::GRAVITY_APPLIED);
    }
    if (componentManager.hasComponent(entityId, ComponentType::GROUNDED)) {
        entity.grounded = componentManager.getComponent<bool>(
            entityId, ComponentType::GROUNDED);
    }

    // Convert network data
    if (componentManager.hasComponent(entityId, ComponentType::NETWORKED)) {
        entity.localOnly = !componentManager.getComponent<bool>(
            entityId, ComponentType::NETWORKED);
    }
    if (componentManager.hasComponent(entityId,
                                      ComponentType::OWNER_CLIENT_ID)) {
        entity.ownerClientId = componentManager.getComponent<int>(
            entityId, ComponentType::OWNER_CLIENT_ID);
    }
    if (componentManager.hasComponent(entityId, ComponentType::LOCAL_ONLY)) {
        entity.localOnly = componentManager.getComponent<bool>(
            entityId, ComponentType::LOCAL_ONLY);
    }

    // Convert render data
    if (componentManager.hasComponent(entityId, ComponentType::VISIBLE)) {
        entity.isActive = componentManager.getComponent<bool>(
            entityId, ComponentType::VISIBLE);
    }
    if (componentManager.hasComponent(entityId, ComponentType::TEXTURE_ID)) {
        entity.textureID = componentManager.getComponent<int>(
            entityId, ComponentType::TEXTURE_ID);
    }
    if (componentManager.hasComponent(entityId, ComponentType::CURRENT_FRAME)) {
        entity.currentFrame = componentManager.getComponent<int>(
            entityId, ComponentType::CURRENT_FRAME);
    }

    // Convert shape data
    if (componentManager.hasComponent(entityId, ComponentType::SHAPE)) {
        entity.shape = componentManager.getComponent<ShapeType>(
            entityId, ComponentType::SHAPE);
    }
    if (componentManager.hasComponent(entityId, ComponentType::RADIUS)) {
        entity.radius = componentManager.getComponent<float>(
            entityId, ComponentType::RADIUS);
    }
    if (componentManager.hasComponent(entityId, ComponentType::VERTICES)) {
        entity.vertices =
            componentManager.getComponent<std::vector<SDL_FPoint>>(
                entityId, ComponentType::VERTICES);
    }
}

bool EntityComponentBridge::createEntityWithComponents(
    EntityID entityId, const FloatPair &position, const FloatPair &scaling,
    int textureId, bool enablePhysics, bool enableNetwork) {
    try {
        // Add transform component
        addTransformComponent(entityId, position, {1.0f, 1.0f}, scaling);

        // Add render component
        addRenderComponent(entityId, textureId, true);

        // Add physics component if enabled
        if (enablePhysics) {
            addPhysicsComponent(entityId, 1.0f, true);
        }

        // Add network component if enabled
        if (enableNetwork) {
            addNetworkComponent(entityId, -1, false);
        }

        return true;
    } catch (const std::exception &e) {
        std::cerr << "Error creating entity with components: " << e.what()
                  << std::endl;
        return false;
    }
}

void EntityComponentBridge::addPhysicsComponent(EntityID entityId, float mass,
                                                bool enableGravity) {
    componentManager.setComponent(entityId, ComponentType::PHYSICS, true);
    componentManager.setComponent(entityId, ComponentType::MASS, mass);
    componentManager.setComponent(entityId, ComponentType::INERTIA, 0.0f);
    componentManager.setComponent(entityId, ComponentType::RESTITUTION, 0.1f);
    componentManager.setComponent(entityId, ComponentType::STATIC_FRICTION,
                                  0.6f);
    componentManager.setComponent(entityId, ComponentType::DYNAMIC_FRICTION,
                                  0.4f);
    componentManager.setComponent(entityId, ComponentType::GRAVITY_APPLIED,
                                  enableGravity);
    componentManager.setComponent(entityId, ComponentType::GROUNDED, false);
}

void EntityComponentBridge::addNetworkComponent(EntityID entityId,
                                                int ownerClientId,
                                                bool localOnly) {
    componentManager.setComponent(entityId, ComponentType::NETWORKED,
                                  !localOnly);
    componentManager.setComponent(entityId, ComponentType::OWNER_CLIENT_ID,
                                  ownerClientId);
    componentManager.setComponent(entityId, ComponentType::LOCAL_ONLY,
                                  localOnly);
}

void EntityComponentBridge::addRenderComponent(EntityID entityId, int textureId,
                                               bool visible) {
    componentManager.setComponent(entityId, ComponentType::VISIBLE, visible);
    componentManager.setComponent(entityId, ComponentType::TEXTURE_ID,
                                  textureId);
    componentManager.setComponent(entityId, ComponentType::CURRENT_FRAME, 0);
    componentManager.setComponent(entityId, ComponentType::COLOR,
                                  SDL_Color{255, 255, 255, 255});
}

void EntityComponentBridge::addTransformComponent(EntityID entityId,
                                                  const FloatPair &position,
                                                  const FloatPair &size,
                                                  const FloatPair &scaling) {
    componentManager.setComponent(entityId, ComponentType::POSITION, position);
    componentManager.setComponent(entityId, ComponentType::SIZE, size);
    componentManager.setComponent(entityId, ComponentType::SCALING, scaling);
    componentManager.setComponent(entityId, ComponentType::ROTATION, 0.0f);

    SDL_FRect hitbox = {position.x, position.y, size.x, size.y};
    componentManager.setComponent(entityId, ComponentType::HITBOX, hitbox);
}

void EntityComponentBridge::syncFromEntity(EntityID entityId,
                                           const Entity &entity) {
    ComponentSystemManager::syncFromEntity(entityId, entity);
}

void EntityComponentBridge::syncToEntity(EntityID entityId, Entity &entity) {
    ComponentSystemManager::syncToEntity(entityId, entity);
}

void EntityComponentBridge::updateEntity(EntityID entityId, float deltaTime) {
    // Update using component systems
    ComponentSystemManager::update(deltaTime);
}

void EntityComponentBridge::renderEntity(EntityID entityId,
                                         SDL_Renderer *renderer) {
    // Render using component systems
    ComponentSystemManager::render(renderer);
}

bool EntityComponentBridge::hasComponents(EntityID entityId) {
    return componentManager.getComponentCount(entityId) > 0;
}

size_t EntityComponentBridge::getComponentCount(EntityID entityId) {
    return componentManager.getComponentCount(entityId);
}

void EntityComponentBridge::removeAllComponents(EntityID entityId) {
    componentManager.removeAllComponents(entityId);
}

void EntityComponentBridge::setPhysicsEnabled(EntityID entityId, bool enabled) {
    componentManager.setComponent(entityId, ComponentType::PHYSICS, enabled);
}

void EntityComponentBridge::setNetworkEnabled(EntityID entityId, bool enabled) {
    componentManager.setComponent(entityId, ComponentType::NETWORKED, enabled);
}

void EntityComponentBridge::setVisible(EntityID entityId, bool visible) {
    componentManager.setComponent(entityId, ComponentType::VISIBLE, visible);
}

FloatPair EntityComponentBridge::getPosition(EntityID entityId) {
    if (componentManager.hasComponent(entityId, ComponentType::POSITION)) {
        return componentManager.getComponent<FloatPair>(
            entityId, ComponentType::POSITION);
    }
    return {0.0f, 0.0f};
}

void EntityComponentBridge::setPosition(EntityID entityId,
                                        const FloatPair &position) {
    componentManager.setComponent(entityId, ComponentType::POSITION, position);
}

Velocity EntityComponentBridge::getVelocity(EntityID entityId) {
    if (componentManager.hasComponent(entityId, ComponentType::VELOCITY)) {
        return componentManager.getComponent<Velocity>(entityId,
                                                       ComponentType::VELOCITY);
    }
    return {{0.0f, 0.0f}, 0.0f};
}

void EntityComponentBridge::setVelocity(EntityID entityId,
                                        const Velocity &velocity) {
    componentManager.setComponent(entityId, ComponentType::VELOCITY, velocity);
}

std::string EntityComponentBridge::getStats() {
    return componentManager.getStats();
}
