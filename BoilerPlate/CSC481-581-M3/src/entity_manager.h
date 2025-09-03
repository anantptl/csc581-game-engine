#pragma once
#include <vector>
#include <memory>

#include "structs.h"
#include "entity.h"

class EntityManager {
public:

    static EntityManager& getInstance();

    // Delete copy constructor and assignment operator to enforce singleton property
    // in otherwords, there can be only one.
    EntityManager(const EntityManager&) = delete;
    EntityManager& operator=(const EntityManager&) = delete;

    void init(int entityCap);

    //Add, remove, and get entities
    void addEntity(Entity* entity);
    bool removeEntity(Entity* entity);

    private:
    std::vector<Entity*> entities;

private:

    // private so no one can create an instance
    EntityManager();
    ~EntityManager();

    std::vector<Entity*> entities;

};