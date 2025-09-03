#include "structs.h"
#include "entity_manager.h"
#include "entity.h"
#include <algorithm>

// this is to be called in init.
EntityManager& EntityManager::getInstance() {
    static EntityManager instance; 
    return instance;
}

void EntityManager::init(int entityCap) {
    entities.reserve(entityCap);
}

void EntityManager::addEntity(Entity* entity) {
    entities.push_back(entity);
}

// naive removal attempt
bool EntityManager::removeEntity(Entity* entity) {
    entities.erase(std::remove(entities.begin(), entities.end(), entity), entities.end());
    return true;
}


