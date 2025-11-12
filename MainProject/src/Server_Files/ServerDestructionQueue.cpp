// this file was restructred from a file that had extensive AI assistance

#include "ServerDestructionQueue.h"
#include "ServerEntityManager.h"
#include <algorithm>
#include <iostream>

void ServerDestructionQueue::scheduleDestruction(EntityID id) {
    if (!id.isValid()) {
        std::cerr << "ServerDestructionQueue: Cannot schedule destruction of invalid "
                     "EntityID"
                  << std::endl;
        return;
    }

    auto it =
        std::find(pendingDestruction_.begin(), pendingDestruction_.end(), id);
    if (it != pendingDestruction_.end()) {
        std::cerr
            << "ServerDestructionQueue: EntityID already scheduled for destruction"
            << std::endl;
        return;
    }

    pendingDestruction_.push_back(id);

    std::cout << "ServerDestructionQueue: Scheduled entity for destruction (index: "
              << id.index << ", generation: " << id.generation << ")"
              << std::endl;
}

void ServerDestructionQueue::processDestructions(ServerEntityManager &entityManager) {
    if (pendingDestruction_.empty()) {
        return;
    }

    std::cout << "ServerDestructionQueue: Processing " << pendingDestruction_.size()
              << " pending destructions" << std::endl;

    for (EntityID id : pendingDestruction_) {
        if (id.isValid()) {
            Entity *entity = entityManager.getEntity(id);
            if (entity) {
                entityManager.destroyEntityImmediate(entity);
            } else {
                std::cerr << "ServerDestructionQueue: Entity not found for EntityID (index: "
                          << id.index << ", generation: " << id.generation << ")" << std::endl;
            }
        } else {
            std::cerr << "ServerDestructionQueue: Skipping invalid EntityID during "
                         "processing"
                      << std::endl;
        }
    }

    pendingDestruction_.clear();

    std::cout << "ServerDestructionQueue: Finished processing destructions"
              << std::endl;
}

void ServerDestructionQueue::clear() {
    if (!pendingDestruction_.empty()) {
        std::cout << "ServerDestructionQueue: Clearing " << pendingDestruction_.size()
                  << " pending destructions without processing" << std::endl;
        pendingDestruction_.clear();
    }
}
