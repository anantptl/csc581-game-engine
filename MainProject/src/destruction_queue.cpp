// this file was created with heavy AI Assistance

#include "destruction_queue.h"
#include <algorithm>
#include <iostream>

void DestructionQueue::scheduleDestruction(Entity* entity) {
    const EntityID* id = &entity->entityID;

    //checking entityID to see if the entity is enrolled in entity pool
    if (!id->isValid()) {
        std::cerr << "DestructionQueue: Cannot schedule destruction of invalid "
                     "EntityID"
                  << std::endl;
        return;
    }

    auto it =
        std::find(pendingDestruction_.begin(), pendingDestruction_.end(), entity);
    if (it != pendingDestruction_.end()) {
        std::cerr
            << "DestructionQueue: EntityID already scheduled for destruction"
            << std::endl;
        return;
    }

    pendingDestruction_.push_back(entity);

}

void DestructionQueue::processDestructions(EntityPool &entity_pool) {
    if (pendingDestruction_.empty()) {
        return;
    }


    for (Entity* entity : pendingDestruction_) {
        if (entity->entityID.isValid()) {
            entity_pool.destroyEntity(entity);
        } else {
            std::cerr << "DestructionQueue: Skipping invalid EntityID during "
                         "processing"
                      << std::endl;
        }
    }

    pendingDestruction_.clear();

}

void DestructionQueue::clear() {
    if (!pendingDestruction_.empty()) {
        std::cout << "DestructionQueue: Clearing " << pendingDestruction_.size()
                  << " pending destructions without processing" << std::endl;
        pendingDestruction_.clear();
    }
}
