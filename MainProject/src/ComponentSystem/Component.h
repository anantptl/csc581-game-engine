#pragma once
#include <string>

struct Entity;

/**
 * @brief Base class for all components that can be attached to an Entity.
 */
class Component {
public:
    virtual ~Component() = default;

    // Lifecycle methods
    virtual void init() {}
    virtual void update(float dt) {}
    virtual void onDestroy() {}

    // helpful to know what components we have - also allows for dirty identification of components, hashes/guid
    // systems required later beyond csc581
    virtual std::string getName() const = 0;

    // Assigns the owning entity
    void setOwner(Entity* owner) { owner_ = owner; }

protected:
    Entity* owner_ = nullptr;
};
