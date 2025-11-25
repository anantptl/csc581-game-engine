// this file was created with major AI Assistance

#include "entity_pool.h"
#include <iostream>
#include <stdexcept>

EntityPool::EntityPool(uint32_t maxEntities)
    : maxEntities_(maxEntities), nextIndex_(0), activeCount_(0) {

    slots_.resize(maxEntities_);

    for (uint32_t i = 0; i < maxEntities_; ++i) {
        slots_[i] = EntitySlot();
    }

    freeIndices_.reserve(maxEntities);
    for (uint32_t i = 0; i < maxEntities; ++i) {
        freeIndices_.push_back(maxEntities - 1 - i);
    }
    std::cout << "EntityPool initialized with capacity: " << maxEntities_
              << std::endl;
}

EntityPool::~EntityPool() {
    clear();
    std::cout << "EntityPool destroyed" << std::endl;
}

Entity* EntityPool::createEntity(int clientId, __uint128_t uuid) {
    if (freeIndices_.empty()) {
        throw std::runtime_error("EntityPool is full");
    }

    uint32_t index = freeIndices_.back();
    freeIndices_.pop_back();
    auto& slot = slots_[index];

    EntitySlot &slot = slots_[index];
    slot.generation++;

    EntityID id(index, slot.generation);

    Entity* loc = slot.getEntityPtr();

    if (uuid == 0)
        slot.entity = new (loc) Entity(clientId, id);
    else
        slot.entity = new (loc) Entity(clientId, id, uuid);

    slot.isActive = true;

    activeCount_++;

    return slot.entity;
}


bool EntityPool::destroyEntity(Entity* entity) {
    if (!entity)
        return false;

    uint32_t index = entity->entityID.index;
    if (index >= slots_.size())
        return false;

    EntitySlot& slot = slots_[index];

    if (!slot.isActive)
        return false;

    // Call destructor but DO NOT free memory
    slot.entity->~Entity();

    slot.entity = nullptr;
    slot.isActive = false;
    freeIndices_.push_back(index);
    activeCount_--;

    return true;
}


Entity *EntityPool::getEntity(EntityID id) const {
    if (!id.isValid() || id.index >= slots_.size())
        return nullptr;

    return slots_[id.index].entity;
}

bool EntityPool::isValid(EntityID id) const {
    if (!id.isValid() || id.index >= maxEntities_) {
        return false;
    }

    const EntitySlot &slot = slots_[id.index];
    return slot.isActive && slot.generation == id.generation &&
           slot.entity != nullptr;
}

std::vector<Entity*> EntityPool::getActiveEntities() const {
    std::vector<Entity*> activeEntities;
    activeEntities.reserve(activeCount_);

    for (uint32_t i = 0; i < maxEntities_; ++i) {
        const EntitySlot &slot = slots_[i];
        if (slot.isActive && slot.entity != nullptr) {
            activeEntities.emplace_back(slot.entity);
        }
    }

    return activeEntities;
}

void EntityPool::clear() {
    for (uint32_t i = 0; i < maxEntities_; ++i) {
        EntitySlot &slot = slots_[i];
        if (slot.isActive && slot.entity) {
            slot.entity->~Entity();
        }
        slot.entity = nullptr;
        slot.isActive = false;
        slot.generation = 0;
    }

    freeIndices_.clear();
    freeIndices_.reserve(maxEntities_);
    for (uint32_t i = 0; i < maxEntities_; ++i)
        freeIndices_.push_back(maxEntities_ - 1 - i);

    activeCount_ = 0;
}


