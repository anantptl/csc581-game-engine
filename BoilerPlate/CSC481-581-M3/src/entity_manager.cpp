#include "structs.h"
#include "entity_manager.h"
#include "entity.h"
#include <algorithm>

// this is to be called in init.
EntityManager& EntityManager::getInstance() {
    static EntityManager instance; 
    return instance;
}

// int entityCap, int textureCap
void EntityManager::init(int entityCap, int textureCap) {
    entities.reserve(entityCap);
}


Entity* EntityManager::instantiateEntity(OrderedPair position, OrderedPair scaling, int textureID) {
    Entity* newEntity = new Entity();
    addEntity(newEntity);
    return newEntity;
}

void EntityManager::addEntity(Entity* entity) {
    entities.push_back(entity);
}

bool EntityManager::removeEntity(Entity* entity) {
    entities.erase(std::remove(entities.begin(), entities.end(), entity), entities.end());
    return true;
}

// naive removal attempt, use iterators if this breaks
bool EntityManager::removeEntity(Entity* entity) {
    entities.erase(std::remove(entities.begin(), entities.end(), entity), entities.end());
    return true;
}


