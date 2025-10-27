// this file was created with minor AI Assistance

#pragma once
#include <memory>
#include <vector>
#include "data_structs.h"
#include <mutex>
#include <utility>
#include "Component.h"  // must come before PhysicsData.h
#include <unordered_map>
#include <typeindex>
#include "engineComponents.h"


/**
 * @class Entity
 * @brief Represents a game entity with position, texture, physics, and
 * animation capabilities
 *
 * The Entity class serves as the fundamental building block for all game
 * objects. It manages position, scaling, velocity, acceleration, texture
 * rendering, and animation. Entities can have physics applied to them and
 * support sprite sheet animations.
 */
class Entity {

  public:
    /**
     * @brief Default constructor that initializes entity with default values
     *
     * Creates a new entity at origin (0,0) with default scaling (1,1),
     * no velocity or acceleration, and physics disabled.
     */
    Entity();

    /**
     * @brief Destructor that cleans up dynamically allocated memory
     *
     * Frees memory allocated for position, scaling, velocity, and acceleration.
     * Note: Texture memory is managed separately by the EntityManager.
     */
    ~Entity();

    // Deep copy
    // Entity(const Entity& other);
    // Entity& operator=(const Entity& other);
    //
    // // Move
    // Entity(Entity&& other) noexcept;
    // Entity& operator=(Entity&& other) noexcept;

    // Add a new component of type T
    template<typename T, typename... Args>
    T* addComponent(Args&&... args);

    // Retrieve an existing component of type T
    template<typename T>
    T* getComponent();

    // THIS IS FOR COMPONENT UPDATES, NOT PHYSICS, RENDERING, ETC
    void update(float dt);
    //SAME AS ABOVE, FOR COMPONENTS ONLY
    void initComponents();


    int ownerClientId = -1;
    mutable std::mutex mtx;

    bool localOnly = false;
    bool isActive = true;


    /** @brief Pointer to the texture used for rendering this entity */
    Texture *texture;

    /** @brief stores index of texture in the texture list - this should be
     * syncronized between server and all clients */
    int textureID;

    /** @brief Current frame index for sprite sheet animation (0-based) */
    int currentFrame;

    /** @brief Collision detection rectangle used by SDL rendering and physics
     */
    SDL_FRect textureBox;

    std::unique_ptr<FloatPair>    scaling;



    /** @brief this is called after all variables, textures, and assets for this
     * entity is loaded in */
    void initializeVariables();

    void setPhysicsApplied(bool physics);

    void setGravityApplied(bool gravity);

  private:
    // cloning of objects if someone wants to do this
    template<typename T>
    static std::unique_ptr<T> clone_uptr(const std::unique_ptr<T>& p) {
        return p ? std::make_unique<T>(*p) : nullptr;
    }

    std::unordered_map<std::type_index, std::unique_ptr<Component>> components;
};

// Template Definitions - must be in header to allow for proper 'template' behavior.
// otherwise, a template for every object type is required if declared in the cpp

template<typename T, typename... Args>
T* Entity::addComponent(Args&&... args) {
    auto type = std::type_index(typeid(T));
    auto comp = std::make_unique<T>(std::forward<Args>(args)...);
    comp->setOwner(this);
    T* ptr = comp.get();
    components[type] = std::move(comp);
    ptr->init();
    return ptr;
}

template<typename T>
T* Entity::getComponent() {
    auto it = components.find(std::type_index(typeid(T)));
    if (it == components.end()) return nullptr;
    return static_cast<T*>(it->second.get());
}