// this file was created with minor AI Assistance

#pragma once
#include <memory>
#include <vector>
#include "data_structs.h"
#include <mutex>
#include <utility>
#include "ComponentSystem/Component.h"
#include <unordered_map>
#include <typeindex>
#include "ComponentSystem/engineComponents.h"

class EntityManager; //forward declare for friend class
class ServerEntityManager;

/**
 * @struct Entity
 * @brief Represents a game entity with position, texture, physics, and
 * animation capabilities
 *
 * The Entity class serves as the fundamental building block for all game
 * objects. It manages position, scaling, velocity, acceleration, texture
 * rendering, and animation. Entities can have physics applied to them and
 * support sprite sheet animations.
 */

constexpr uint32_t MAX_COMPONENTS = 8;

// global counter shared by all component types
inline uint8_t g_ComponentTypeCounter = 0;

template<typename T>
struct AutoComponentID {
    static uint8_t value() {
        static const uint8_t id = g_ComponentTypeCounter++;
        return id;
    }
};




struct Entity {

  public:
    /**
     * @brief Default constructor that initializes entity with default values
     *
     * Creates a new entity at origin (0,0) with default scaling (1,1),
     * no velocity or acceleration, and physics disabled.
     */
    Entity();

    Entity(int clientId, EntityID id);

    Entity(int clientId, EntityID id, __uint128_t uuid);

    /**
     * @brief Destructor that cleans up dynamically allocated memory
     *
     * Frees memory allocated for position, scaling, velocity, and acceleration.
     * Note: Texture memory is managed separately by the EntityManager.
     */
    ~Entity() = default;

    // Deep copy
    // Entity(const Entity& other);
    // Entity& operator=(const Entity& other);
    //
    // // Move
    // Entity(Entity&& other) noexcept;
    // Entity& operator=(Entity&& other) noexcept;

    // Retrieve an existing component of type T
    template<typename T>

    // THIS IS FOR COMPONENT UPDATES, NOT PHYSICS, RENDERING, ETC
    void update(float dt);
    //SAME AS ABOVE, FOR COMPONENTS ONLY
    void initComponents();

    void update(float dt);

    /** @brief this is called after all variables, textures, and assets for this
     * entity is loaded in */
    void initializeVariables();

    void setPhysicsApplied(bool physics);

    void setGravityApplied(bool gravity);

    std::string name() const { return eName; }

    void setName(const std::string& name) { eName = name; }

    const int ownerClientId;
    const __uint128_t  UUID;
    const EntityID entityID;

    bool localOnly = false;
    bool isActive = true;
    mutable std::mutex mtx;
    template<typename T>

    T* getComponent() {
        const uint8_t cid = AutoComponentID<T>::value();
        if (!(componentMask & (1ull << cid))) return nullptr;
        return static_cast<T*>(components[cid]);
    }

    template<typename T>
    void registerComponent(T* comp) {
        const uint8_t cid = AutoComponentID<T>::value();
        components[cid] = comp;
        componentMask |= (1ull << cid);
        componentCount++;
    }

  private:
    friend class EntityManager; // entity manager can see into all entity objects
    friend class ServerEntityManager; // entity manager can see into all entity objects

    // Entity sees all components as Component*; T-casts happen in template accessors.
    Component* components[MAX_COMPONENTS] = {};
    uint64_t componentMask = 0;

    FixedString<16> eName;

    int componentCount = 0;
};
