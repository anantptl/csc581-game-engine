#pragma once
#include <string>

class GameObject;

/**
 * @brief Base class for all components that can be attached to a GameObject.
 */
class Component {
public:
    virtual ~Component() = default;

    // Lifecycle methods
    virtual void init() {}
    virtual void update(float dt) {}
    virtual void onDestroy() {}

    // helpful to know what components we have - also allows for dirty identification of components, hashes/guid
    // systems required later beyond csc584
    virtual std::string getName() const = 0;

    // Assigns the owning entity
    void setOwner(GameObject* owner) { owner_ = owner; }

protected:
    GameObject* owner_ = nullptr;
};
