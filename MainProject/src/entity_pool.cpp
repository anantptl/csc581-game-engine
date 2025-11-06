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

    std::cout << "EntityPool initialized with capacity: " << maxEntities_
              << std::endl;
}

EntityPool::~EntityPool() {
    clear();
    std::cout << "EntityPool destroyed" << std::endl;
}

Entity* EntityPool::createEntity(int clientId, __uint128_t uuid) {
    if (activeCount_ >= maxEntities_) {
        std::cerr << "EntityPool: Cannot create entity - pool is full ("
                  << activeCount_ << "/" << maxEntities_ << ")" << std::endl;
        throw std::runtime_error("EntityPool: Cannot create entity - pool is full");
    }

    uint32_t index = getNextIndex();
    if (index >= maxEntities_) {
        std::cerr << "EntityPool: No available indices" << std::endl;
        throw std::runtime_error("EntityPool: No available indices");
    }

    EntitySlot &slot = slots_[index];
    slot.generation++;
    EntityID id(index, slot.generation);
    if (uuid == 0)
        slot.entity = new Entity(clientId, id);
    else
        slot.entity = new Entity(clientId, id, uuid);
    slot.isActive = true;

    activeCount_++;


    std::cout << "EntityPool: Created entity at index " << index
              << " (generation " << slot.generation << ")" << std::endl;

    return slots_[index].entity;
}

bool EntityPool::destroyEntity(Entity* entity) {
    const EntityID* id = &entity->entityID;
    if (!id->isValid() || id->index >= maxEntities_) {
        std::cerr << "EntityPool: Invalid EntityID for destruction"
                  << std::endl;
        return false;
    }

    EntitySlot &slot = slots_[id->index];

    if (!slot.isActive || slot.generation != id->generation) {
        std::cerr << "EntityPool: EntityID generation mismatch - entity may "
                     "already be destroyed"
                  << std::endl;
        return false;
    }

    if (slot.entity) {
        delete slot.entity;
        slot.entity = nullptr;
    }

    slot.isActive = false;
    slot.generation++;

    recycleIndex(id->index);

    activeCount_--;

    std::cout << "EntityPool: Destroyed entity at index " << id->index
              << " (new generation " << slot.generation << ")" << std::endl;

    return true;
}

Entity *EntityPool::getEntity(EntityID id) const {
    if (!isValid(id)) {
        return nullptr;
    }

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
        if (slot.entity) {
            delete slot.entity;
            slot.entity = nullptr;
        }
        slot.isActive = false;
        slot.generation = 0;
    }

    while (!freeIndices_.empty()) {
        freeIndices_.pop();
    }

    nextIndex_ = 0;
    activeCount_ = 0;

    std::cout << "EntityPool: Cleared all entities" << std::endl;
}

uint32_t EntityPool::getNextIndex() {
    if (!freeIndices_.empty()) {
        uint32_t index = freeIndices_.front();
        freeIndices_.pop();
        return index;
    }

    if (nextIndex_ < maxEntities_) {
        return nextIndex_++;
    }

    return maxEntities_;
}

void EntityPool::recycleIndex(uint32_t index) {
    if (index < maxEntities_) {
        freeIndices_.push(index);
    }
}
