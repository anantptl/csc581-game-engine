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

    void init(int entityCap, int textureCap);


    Entity* instantiateEntity(int textureID = -1, int posX = 0, int posY = 0, 
                              int scaleX = 0, int scaleY = 0);
private:
    // private so no one can create an instance
    EntityManager();
    ~EntityManager();

    std::vector<Entity*> entities;

    std::vector<Texture*> textures;

    // for code organization sake, keep these separate so tracking adds and removals
    // can be logged in the future
    void addEntity(Entity* entity);
    bool removeEntity(Entity* entity);
};