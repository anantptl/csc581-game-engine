#include "entity_pool.h"
#include <iostream>

/**
 * @brief Constructor - initializes the entity pool
 * @param maxEntities Maximum number of entities the pool can hold
 */
EntityPool::EntityPool(uint32_t maxEntities)
    : maxEntities_(maxEntities), nextIndex_(0), activeCount_(0) {

    /**
     * @brief Pre-allocate slots
     */
    slots_.resize(maxEntities_);

    /**
     * @brief Initialize all slots as empty
     */
    for (uint32_t i = 0; i < maxEntities_; ++i) {
        slots_[i] = EntitySlot();
    }

    std::cout << "EntityPool initialized with capacity: " << maxEntities_
              << std::endl;
}

/**
 * @brief Destructor - cleans up all entities and memory
 */
EntityPool::~EntityPool() {
    clear();
    std::cout << "EntityPool destroyed" << std::endl;
}

/**
 * @brief Create a new entity in the pool
 * @return EntityID of the created entity, or INVALID_ENTITY_ID if pool is full
 */
EntityID EntityPool::createEntity() {
    /**
     * @brief Check if pool is full
     */
    if (activeCount_ >= maxEntities_) {
        std::cerr << "EntityPool: Cannot create entity - pool is full ("
                  << activeCount_ << "/" << maxEntities_ << ")" << std::endl;
        return INVALID_ENTITY_ID;
    }

    /**
     * @brief Get next available index
     */
    uint32_t index = getNextIndex();
    if (index >= maxEntities_) {
        std::cerr << "EntityPool: No available indices" << std::endl;
        return INVALID_ENTITY_ID;
    }

    /**
     * @brief Get reference to slot
     */
    EntitySlot &slot = slots_[index];

    /**
     * @brief Create new entity
     */
    slot.entity = new Entity();
    slot.generation++;
    slot.isActive = true;

    activeCount_++;

    EntityID id(index, slot.generation);

    std::cout << "EntityPool: Created entity at index " << index
              << " (generation " << slot.generation << ")" << std::endl;

    return id;
}

/**
 * @brief Destroy an entity and recycle its slot
 * @param id EntityID of the entity to destroy
 * @return True if entity was successfully destroyed, false if ID is invalid
 */
bool EntityPool::destroyEntity(EntityID id) {
    /**
     * @brief Validate EntityID
     */
    if (!id.isValid() || id.index >= maxEntities_) {
        std::cerr << "EntityPool: Invalid EntityID for destruction"
                  << std::endl;
        return false;
    }

    EntitySlot &slot = slots_[id.index];

    /**
     * @brief Check if slot is active and generation matches
     */
    if (!slot.isActive || slot.generation != id.generation) {
        std::cerr << "EntityPool: EntityID generation mismatch - entity may "
                     "already be destroyed"
                  << std::endl;
        return false;
    }

    /**
     * @brief Clean up entity
     */
    if (slot.entity) {
        delete slot.entity;
        slot.entity = nullptr;
    }

    /**
     * @brief Mark slot as inactive and increment generation
     */
    slot.isActive = false;
    slot.generation++;

    /**
     * @brief Recycle the index
     */
    recycleIndex(id.index);

    activeCount_--;

    std::cout << "EntityPool: Destroyed entity at index " << id.index
              << " (new generation " << slot.generation << ")" << std::endl;

    return true;
}

/**
 * @brief Get entity by EntityID
 * @param id EntityID to look up
 * @return Pointer to entity, or nullptr if ID is invalid
 */
Entity *EntityPool::getEntity(EntityID id) const {
    if (!isValid(id)) {
        return nullptr;
    }

    return slots_[id.index].entity;
}

/**
 * @brief Check if an EntityID is valid
 * @param id EntityID to validate
 * @return True if ID is valid and points to an active entity
 */
bool EntityPool::isValid(EntityID id) const {
    if (!id.isValid() || id.index >= maxEntities_) {
        return false;
    }

    const EntitySlot &slot = slots_[id.index];
    return slot.isActive && slot.generation == id.generation &&
           slot.entity != nullptr;
}

/**
 * @brief Get all active EntityIDs (for iteration)
 * @return Vector of all active EntityIDs
 */
std::vector<EntityID> EntityPool::getActiveEntities() const {
    std::vector<EntityID> activeEntities;
    activeEntities.reserve(activeCount_);

    for (uint32_t i = 0; i < maxEntities_; ++i) {
        const EntitySlot &slot = slots_[i];
        if (slot.isActive && slot.entity != nullptr) {
            activeEntities.emplace_back(i, slot.generation);
        }
    }

    return activeEntities;
}

/**
 * @brief Clear all entities and reset the pool
 */
void EntityPool::clear() {
    /**
     * @brief Destroy all active entities
     */
    for (uint32_t i = 0; i < maxEntities_; ++i) {
        EntitySlot &slot = slots_[i];
        if (slot.entity) {
            delete slot.entity;
            slot.entity = nullptr;
        }
        slot.isActive = false;
        slot.generation = 0;
    }

    /**
     * @brief Clear free indices queue and reset
     */
    while (!freeIndices_.empty()) {
        freeIndices_.pop();
    }

    nextIndex_ = 0;
    activeCount_ = 0;

    std::cout << "EntityPool: Cleared all entities" << std::endl;
}

/**
 * @brief Get the next available index (either from free queue or nextIndex_)
 * @return Available index, or maxEntities_ if pool is full
 */
uint32_t EntityPool::getNextIndex() {
    /**
     * @brief First, try to get an index from the free queue
     */
    if (!freeIndices_.empty()) {
        uint32_t index = freeIndices_.front();
        freeIndices_.pop();
        return index;
    }

    /**
     * @brief If no free indices, use nextIndex_
     */
    if (nextIndex_ < maxEntities_) {
        return nextIndex_++;
    }

    /**
     * @brief Pool is full
     */
    return maxEntities_;
}

/**
 * @brief Add an index to the free queue for recycling
 * @param index Index to recycle
 */
void EntityPool::recycleIndex(uint32_t index) {
    if (index < maxEntities_) {
        freeIndices_.push(index);
    }
}
