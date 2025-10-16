// this file was restructred from a file that had extensive AI assistance

#pragma once
#include "../data_structs.h"
#include <vector>

/**
 * @brief forward declaration
 */
class ServerEntityManager;

/**
 * @class ServerDestructionQueue
 * @brief Manages deferred entity destruction for safe removal during iteration
 *
 * Collects EntityIDs that need to be destroyed and processes them at a safe
 * time (typically at the end of a frame or update cycle). This prevents issues
 * with modifying containers while iterating over them.
 */
class ServerDestructionQueue {
  public:
    /**
     * @brief Default constructor
     */
    ServerDestructionQueue() = default;

    /**
     * @brief Destructor
     */
    ~ServerDestructionQueue() = default;

    /**
     * @brief Schedule an entity for destruction
     * @param id EntityID to destroy
     *
     * Adds the EntityID to the pending destruction list. The entity will be
     * destroyed when processDestructions() is called.
     */
    void scheduleDestruction(EntityID id);

    /**
     * @brief Process all pending destructions
     * @param entityManager Reference to EntityManager to perform actual
     * destruction
     *
     * Destroys all entities in the pending destruction list and clears the
     * list. This should be called at a safe time (e.g., end of frame) to avoid
     * modifying containers during iteration.
     */
    void processDestructions(ServerEntityManager &entityManager);

    /**
     * @brief Clear all pending destructions without processing them
     *
     * Removes all EntityIDs from the pending destruction list without
     * actually destroying the entities. Use with caution.
     */
    void clear();

    /**
     * @brief Get the number of pending destructions
     * @return Count of entities scheduled for destruction
     */
    size_t getPendingCount() const { return pendingDestruction_.size(); }

    /**
     * @brief Check if there are any pending destructions
     * @return True if there are entities scheduled for destruction
     */
    bool hasPendingDestructions() const { return !pendingDestruction_.empty(); }

    /**
     * @brief Get all pending destruction EntityIDs (for debugging)
     * @return Vector of EntityIDs scheduled for destruction
     */
    const std::vector<EntityID> &getPendingDestructions() const {
        return pendingDestruction_;
    }

  private:
    std::vector<EntityID> pendingDestruction_; // List of EntityIDs to destroy
};
