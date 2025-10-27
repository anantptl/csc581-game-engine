#include "../ComponentSystems.hpp"
#include "../Client_Files/entity_manager.h"
#include "ComponentManager.hpp"
#include "../physics.h"

// External references
extern EntityManager &entityManager;
extern ComponentManager &componentManager;

// PhysicsSystem implementation
void PhysicsSystem::update(float deltaTime) {
    applyGravity(deltaTime);
    integrateForces(deltaTime);
    handleCollisions(deltaTime);
}

void PhysicsSystem::applyGravity(float deltaTime) {
    auto physicsEntities = getPhysicsEntities();

    for (EntityID entityId : physicsEntities) {
        Entity *entity = entityManager.getEntity(entityId);
        if (!entity)
            continue;

        if (componentManager.hasComponent(entityId,
                                          ComponentType::GRAVITY_APPLIED)) {
            bool gravityApplied = componentManager.getComponent<bool>(
                entityId, ComponentType::GRAVITY_APPLIED);
            if (gravityApplied) {
                Physics::applyGravity(*entity, deltaTime);
            }
        }
    }
}

void PhysicsSystem::integrateForces(float deltaTime) {
    auto physicsEntities = getPhysicsEntities();

    for (EntityID entityId : physicsEntities) {
        Entity *entity = entityManager.getEntity(entityId);
        if (!entity)
            continue;

        // Note: integrateForces is not implemented in the current Physics class
        // This would be where physics integration would happen
    }
}

void PhysicsSystem::handleCollisions(float deltaTime) {
    auto physicsEntities = getPhysicsEntities();

    // Simple collision detection between physics entities
    for (size_t i = 0; i < physicsEntities.size(); ++i) {
        for (size_t j = i + 1; j < physicsEntities.size(); ++j) {
            Entity *entityA = entityManager.getEntity(physicsEntities[i]);
            Entity *entityB = entityManager.getEntity(physicsEntities[j]);

            if (!entityA || !entityB)
                continue;

            CollisionInfo collision =
                Physics::checkCollision(*entityA, *entityB);
            if (collision.colliding) {
                Physics::resolveCollision(*entityA, *entityB, collision);
            }
        }
    }
}

void PhysicsSystem::syncFromEntity(EntityID entityId, const Entity &entity) {
    // Sync physics data from entity to components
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
}

void PhysicsSystem::syncToEntity(EntityID entityId, Entity &entity) {
    // Sync physics data from components to entity
    if (componentManager.hasComponent(entityId, ComponentType::PHYSICS)) {
        bool physicsEnabled = componentManager.getComponent<bool>(
            entityId, ComponentType::PHYSICS);
        entity.physicsApplied = physicsEnabled;

        if (componentManager.hasComponent(entityId, ComponentType::MASS)) {
            entity.mass = componentManager.getComponent<float>(
                entityId, ComponentType::MASS);
        }
        if (componentManager.hasComponent(entityId, ComponentType::INERTIA)) {
            entity.inertia = componentManager.getComponent<float>(
                entityId, ComponentType::INERTIA);
        }
        if (componentManager.hasComponent(entityId,
                                          ComponentType::RESTITUTION)) {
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
    }
}

std::vector<EntityID> PhysicsSystem::getPhysicsEntities() {
    return componentManager.getEntitiesWithComponent(ComponentType::PHYSICS);
}

// NetworkSystem implementation
void NetworkSystem::update(float deltaTime) { processPendingOperations(); }

void NetworkSystem::sendEntityState(EntityID entityId) {
    // Implementation would send entity state over network
    // This is a placeholder for network communication
    markForSync(entityId);
}

void NetworkSystem::receiveEntityState(EntityID entityId,
                                       const std::vector<uint8_t> &data) {
    // Implementation would receive and apply network state
    // This is a placeholder for network communication
}

void NetworkSystem::syncFromEntity(EntityID entityId, const Entity &entity) {
    // Sync network data from entity to components
    componentManager.setComponent(entityId, ComponentType::NETWORKED,
                                  !entity.localOnly);
    componentManager.setComponent(entityId, ComponentType::OWNER_CLIENT_ID,
                                  entity.ownerClientId);
    componentManager.setComponent(entityId, ComponentType::LOCAL_ONLY,
                                  entity.localOnly);
}

void NetworkSystem::syncToEntity(EntityID entityId, Entity &entity) {
    // Sync network data from components to entity
    if (componentManager.hasComponent(entityId, ComponentType::NETWORKED)) {
        bool networked = componentManager.getComponent<bool>(
            entityId, ComponentType::NETWORKED);
        entity.localOnly = !networked;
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
}

void NetworkSystem::markForSync(EntityID entityId) {
    componentManager.setComponent(entityId, ComponentType::NETWORKED, true);
}

void NetworkSystem::processPendingOperations() {
    auto networkedEntities = getNetworkedEntities();

    for (EntityID entityId : networkedEntities) {
        // Process network operations for this entity
        // This is where network sync logic would go
    }
}

std::vector<EntityID> NetworkSystem::getNetworkedEntities() {
    return componentManager.getEntitiesWithComponent(ComponentType::NETWORKED);
}

// RenderSystem implementation
void RenderSystem::render(SDL_Renderer *renderer) {
    auto visibleEntities = getVisibleEntities();

    for (EntityID entityId : visibleEntities) {
        renderEntity(renderer, entityId);
    }
}

void RenderSystem::renderDebug(SDL_Renderer *renderer) {
    // Render debug information for entities
    // This would show component information, hitboxes, etc.
}

void RenderSystem::updateAnimations(float deltaTime) {
    auto visibleEntities = getVisibleEntities();

    for (EntityID entityId : visibleEntities) {
        if (componentManager.hasComponent(entityId,
                                          ComponentType::CURRENT_FRAME)) {
            // Update animation frame logic here
            // This is a placeholder for animation updates
        }
    }
}

void RenderSystem::syncFromEntity(EntityID entityId, const Entity &entity) {
    // Sync render data from entity to components
    componentManager.setComponent(entityId, ComponentType::VISIBLE,
                                  entity.isActive);
    componentManager.setComponent(entityId, ComponentType::TEXTURE_ID,
                                  entity.textureID);
    componentManager.setComponent(entityId, ComponentType::CURRENT_FRAME,
                                  entity.currentFrame);
}

void RenderSystem::syncToEntity(EntityID entityId, Entity &entity) {
    // Sync render data from components to entity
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
}

std::vector<EntityID> RenderSystem::getVisibleEntities() {
    return componentManager.getEntitiesWithComponent(ComponentType::VISIBLE);
}

void RenderSystem::renderEntity(SDL_Renderer *renderer, EntityID entityId) {
    Entity *entity = entityManager.getEntity(entityId);
    if (!entity)
        return;

    // Use existing entity rendering logic
    // This would integrate with the existing EntityManager rendering
}

// TransformSystem implementation
void TransformSystem::update(float deltaTime) {
    auto transformEntities = getTransformEntities();

    for (EntityID entityId : transformEntities) {
        updateHitbox(entityId);
    }
}

void TransformSystem::updateHitbox(EntityID entityId) {
    if (componentManager.hasComponent(entityId, ComponentType::POSITION) &&
        componentManager.hasComponent(entityId, ComponentType::SIZE)) {

        FloatPair position = componentManager.getComponent<FloatPair>(
            entityId, ComponentType::POSITION);
        FloatPair size = componentManager.getComponent<FloatPair>(
            entityId, ComponentType::SIZE);

        SDL_FRect hitbox = {position.x, position.y, size.x, size.y};
        componentManager.setComponent(entityId, ComponentType::HITBOX, hitbox);
    }
}

void TransformSystem::syncFromEntity(EntityID entityId, const Entity &entity) {
    // Sync transform data from entity to components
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
}

void TransformSystem::syncToEntity(EntityID entityId, Entity &entity) {
    // Sync transform data from components to entity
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
}

std::vector<EntityID> TransformSystem::getTransformEntities() {
    return componentManager.getEntitiesWithComponent(ComponentType::POSITION);
}

// ComponentSystemManager implementation
void ComponentSystemManager::initialize() { componentManager.initialize(); }

void ComponentSystemManager::shutdown() { componentManager.shutdown(); }

void ComponentSystemManager::update(float deltaTime) {
    TransformSystem::update(deltaTime);
    PhysicsSystem::update(deltaTime);
    NetworkSystem::update(deltaTime);
    RenderSystem::updateAnimations(deltaTime);
}

void ComponentSystemManager::render(SDL_Renderer *renderer) {
    RenderSystem::render(renderer);
    RenderSystem::renderDebug(renderer);
}

void ComponentSystemManager::syncFromEntity(EntityID entityId,
                                            const Entity &entity) {
    TransformSystem::syncFromEntity(entityId, entity);
    PhysicsSystem::syncFromEntity(entityId, entity);
    NetworkSystem::syncFromEntity(entityId, entity);
    RenderSystem::syncFromEntity(entityId, entity);
}

void ComponentSystemManager::syncToEntity(EntityID entityId, Entity &entity) {
    TransformSystem::syncToEntity(entityId, entity);
    PhysicsSystem::syncToEntity(entityId, entity);
    NetworkSystem::syncToEntity(entityId, entity);
    RenderSystem::syncToEntity(entityId, entity);
}
