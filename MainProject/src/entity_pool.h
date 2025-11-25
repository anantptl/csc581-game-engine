// this file was created with major AI Assistance

#pragma once
#include "entity.h"
#include "entity_id.h"
#include <cstdint>
#include <queue>
#include <vector>

/**
 * @struct EntitySlot
 * @brief Represents a slot in the entity pool
 *
 * Contains the entity pointer, generation counter, and active state.
 * When an entity is destroyed, the generation is incremented to invalidate
 * old EntityIDs pointing to this slot.
 */
struct EntitySlot {
    alignas(Entity) unsigned char storage[sizeof(Entity)];
    Entity* entity = nullptr;
    uint32_t generation = 0;
    bool isActive = false;

    Entity* getEntityPtr() {
        return reinterpret_cast<Entity*>(&storage[0]);
    }

    bool isEmpty() const { return generation == 0; }
    bool isActiveSlot() const { return isActive && entity != nullptr; }
};


/**
 * @class EntityPool
 * @brief Memory pool for efficient entity allocation and deallocation
 *
 * Manages a fixed-size pool of entity slots with index recycling.
 * When entities are destroyed, their indices are added to a free queue
 * for reuse by new entities. Uses generation counters to prevent
 * use-after-free errors.
 */
class EntityPool {
  public:
    /**
     * @brief Constructor
     * @param maxEntities Maximum number of entities the pool can hold
     */
    explicit EntityPool(uint32_t maxEntities = 10000);

    /**
     * @brief Destructor - cleans up all entities and memory
     */
    ~EntityPool();

    /**
     * @brief Create a new entity in the pool
     * @return EntityID of the created entity, or INVALID_ENTITY_ID if pool is
     * full
     */
    Entity* createEntity(int clientId = -1, __uint128_t id = 0);

    /**
     * @brief Destroy an entity and recycle its slot
     * @param id EntityID of the entity to destroy
     * @return True if entity was successfully destroyed, false if ID is invalid
     */
    bool destroyEntity(Entity* id);

    /**
     * @brief Get entity by EntityID
     * @param id EntityID to look up
     * @return Pointer to entity, or nullptr if ID is invalid
     */
    Entity *getEntity(EntityID id) const;

    /**
     * @brief Check if an EntityID is valid
     * @param id EntityID to validate
     * @return True if ID is valid and points to an active entity
     */
    bool isValid(EntityID id) const;

    /**
     * @brief Get the number of active entities
     * @return Count of active entities
     */
    uint32_t getActiveCount() const { return activeCount_; }

    /**
     * @brief Get the maximum number of entities
     * @return Maximum entity capacity
     */
    uint32_t getMaxEntities() const { return maxEntities_; }

    /**
     * @brief Get the number of free slots
     * @return Count of available slots
     */
    uint32_t getFreeCount() const { return freeIndices_.size(); }

    /**
     * @brief Get all active EntityIDs (for iteration)
     * @return Vector of all active EntityIDs
     */
    std::vector<Entity*> getActiveEntities() const;

    /**
     * @brief Clear all entities and reset the pool
     */
    void clear();

  private:
    std::vector<EntitySlot> slots_;    // Fixed-size entity slots
    std::vector<uint32_t>   freeIndices_;
    uint32_t nextIndex_;               // Next available index for new entities
    uint32_t maxEntities_;             // Maximum number of entities
    uint32_t activeCount_;             // Current number of active entities

};
