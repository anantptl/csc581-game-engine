#include "destruction_queue.h"
#include "entity_manager.h"
#include <algorithm>
#include <iostream>

/**
 * @brief Schedule an entity for destruction
 * @param id EntityID to destroy
 *
 * Adds the EntityID to the pending destruction list. The entity will be
 * destroyed when processDestructions() is called.
 */
void DestructionQueue::scheduleDestruction(EntityID id) {
    if (!id.isValid()) {
        std::cerr << "DestructionQueue: Cannot schedule destruction of invalid "
                     "EntityID"
                  << std::endl;
        return;
    }

    /**
     * @brief Check if already scheduled for destruction
     */
    auto it =
        std::find(pendingDestruction_.begin(), pendingDestruction_.end(), id);
    if (it != pendingDestruction_.end()) {
        std::cerr
            << "DestructionQueue: EntityID already scheduled for destruction"
            << std::endl;
        return;
    }

    pendingDestruction_.push_back(id);

    std::cout << "DestructionQueue: Scheduled entity for destruction (index: "
              << id.index << ", generation: " << id.generation << ")"
              << std::endl;
}

/**
 * @brief Process all pending destructions
 * @param entityManager Reference to EntityManager to perform actual destruction
 *
 * Destroys all entities in the pending destruction list and clears the list.
 * This should be called at a safe time (e.g., end of frame) to avoid
 * modifying containers during iteration.
 */
void DestructionQueue::processDestructions(EntityManager &entityManager) {
    if (pendingDestruction_.empty()) {
        return;
    }

    std::cout << "DestructionQueue: Processing " << pendingDestruction_.size()
              << " pending destructions" << std::endl;

    /**
     * @brief Process each pending destruction
     */
    for (EntityID id : pendingDestruction_) {
        if (id.isValid()) {
            entityManager.destroyEntityImmediate(id);
        } else {
            std::cerr << "DestructionQueue: Skipping invalid EntityID during "
                         "processing"
                      << std::endl;
        }
    }

    /**
     * @brief Clear the pending list
     */
    pendingDestruction_.clear();

    std::cout << "DestructionQueue: Finished processing destructions"
              << std::endl;
}

/**
 * @brief Clear all pending destructions without processing them
 *
 * Removes all EntityIDs from the pending destruction list without
 * actually destroying the entities. Use with caution.
 */
void DestructionQueue::clear() {
    if (!pendingDestruction_.empty()) {
        std::cout << "DestructionQueue: Clearing " << pendingDestruction_.size()
                  << " pending destructions without processing" << std::endl;
        pendingDestruction_.clear();
    }
}
