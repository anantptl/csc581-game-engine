// this file was created with heavy AI Assistance

#include "destruction_queue.h"
#include "entity_manager.h"
#include <algorithm>
#include <iostream>

void DestructionQueue::scheduleDestruction(EntityID id) {
    if (!id.isValid()) {
        std::cerr << "DestructionQueue: Cannot schedule destruction of invalid "
                     "EntityID"
                  << std::endl;
        return;
    }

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

void DestructionQueue::processDestructions(EntityManager &entityManager) {
    if (pendingDestruction_.empty()) {
        return;
    }

    std::cout << "DestructionQueue: Processing " << pendingDestruction_.size()
              << " pending destructions" << std::endl;

    for (EntityID id : pendingDestruction_) {
        if (id.isValid()) {
            entityManager.destroyEntityImmediate(id);
        } else {
            std::cerr << "DestructionQueue: Skipping invalid EntityID during "
                         "processing"
                      << std::endl;
        }
    }

    pendingDestruction_.clear();

    std::cout << "DestructionQueue: Finished processing destructions"
              << std::endl;
}

void DestructionQueue::clear() {
    if (!pendingDestruction_.empty()) {
        std::cout << "DestructionQueue: Clearing " << pendingDestruction_.size()
                  << " pending destructions without processing" << std::endl;
        pendingDestruction_.clear();
    }
}
