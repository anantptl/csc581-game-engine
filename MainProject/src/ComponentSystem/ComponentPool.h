// ComponentPool.h
#pragma once

#include <memory>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include "../entity.h"

// Fixed-capacity pool storing components of type T,
// keyed by EntityID (one T-instance per entity max).
template<typename T>
class ComponentPool {
public:
    explicit ComponentPool(std::size_t capacity)
        : capacity_(static_cast<uint32_t>(capacity)),
          size_(0)
    {
        if (capacity_ == 0) {
            throw std::invalid_argument("ComponentPool capacity must be > 0");
        }

        data_ = std::unique_ptr<T[]>(new T[capacity_]);
        owner_.resize(capacity_, EntityID{});

        freeList_.reserve(capacity_);
        for (uint32_t i = 0; i < capacity_; ++i) {
            freeList_.push_back(capacity_ - 1 - i);
        }
    }

    ComponentPool(const ComponentPool&) = delete;
    ComponentPool& operator=(const ComponentPool&) = delete;

    // Construct T in-place for the given entity, forwarding args to T's ctor.
    template<typename... Args>
    T* emplace(const EntityID& entityId, Args&&... args) {
        if (!entityId.isValid()) {
            throw std::runtime_error("ComponentPool::emplace - invalid EntityID");
        }

        if (indexOf_.find(entityId) != indexOf_.end()) {
            throw std::runtime_error("ComponentPool::emplace - component already exists for entity");
        }

        if (freeList_.empty()) {
            throw std::runtime_error("ComponentPool full: no free slots");
        }

        uint32_t idx = freeList_.back();
        freeList_.pop_back();

        T* instance = new (&data_[idx]) T(std::forward<Args>(args)...); // placement new
        owner_[idx] = entityId;
        indexOf_[entityId] = idx;
        ++size_;
        return instance;
    }

    // Destroy component for entityId if it exists.
    void remove(const EntityID& entityId) {
        auto it = indexOf_.find(entityId);
        if (it == indexOf_.end()) {
            return;
        }

        uint32_t idx = it->second;
        data_[idx].~T();
        owner_[idx] = EntityID{}; // invalid
        indexOf_.erase(it);
        freeList_.push_back(idx);
        --size_;
    }

    // Get pointer or nullptr.
    T* get(const EntityID& entityId) {
        auto it = indexOf_.find(entityId);
        if (it == indexOf_.end()) return nullptr;
        return &data_[it->second];
    }

    const T* get(const EntityID& entityId) const {
        auto it = indexOf_.find(entityId);
        if (it == indexOf_.end()) return nullptr;
        return &data_[it->second];
    }

    bool has(const EntityID& entityId) const {
        return indexOf_.find(entityId) != indexOf_.end();
    }

    uint32_t size() const noexcept { return size_; }
    uint32_t capacity() const noexcept { return capacity_; }

    // Iterate over all active components.
    // Func: void(T& component, const EntityID& owner)
    template<typename Func>
    void forEach(Func&& func) {
        for (uint32_t i = 0; i < capacity_; ++i) {
            if (owner_[i].isValid()) {
                func(data_[i], owner_[i]);
            }
        }
    }

private:
    std::unique_ptr<T[]> data_;   // raw storage for T
    std::vector<EntityID> owner_; // owner entity for each index

    std::unordered_map<EntityID, uint32_t, EntityIDHasher> indexOf_;
    std::vector<uint32_t> freeList_;

    uint32_t capacity_;
    uint32_t size_;
};
