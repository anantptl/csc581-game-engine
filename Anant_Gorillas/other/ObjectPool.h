#pragma once
#include <vector>
#include <functional>
#include <memory>
#include <iostream>

/**
 * \brief Generic Object Pool (Satisfies Section 1: Memory Management)
 * Allocates raw memory blocks to avoid invoking Copy/Move constructors on objects 
 * like 'Entity' that contain Mutexes.
 */
template <typename T>
class ObjectPool {
public:
    using ResetFn = std::function<void(T*)>;

    ObjectPool(size_t size) {
        expand(size);
    }

    T* acquire(ResetFn reset = nullptr) {
        if (freeList_.empty()) {
            std::cerr << "[ObjectPool] Pool exhausted! Returning nullptr." << std::endl;
            return nullptr;
        }

        T* obj = freeList_.back();
        freeList_.pop_back();

        if (reset) {
            reset(obj);
        }
        return obj;
    }

    void release(T* obj) {
        freeList_.push_back(obj);
    }

    size_t activeCount() const {
        return (poolData_.size() / sizeof(T)) - freeList_.size();
    }

private:
    void expand(size_t count) {
        // Allocate raw bytes instead of T objects to avoid Copy/Move issues with Mutexes
        size_t currentSize = poolData_.size();
        poolData_.resize(currentSize + (count * sizeof(T)));
        
        // Calculate pointers to the new slots
        // Note: reinterpret_cast is required here because we are treating raw bytes as Objects
        char* start = poolData_.data() + currentSize;
        for (size_t i = 0; i < count; ++i) {
            T* ptr = reinterpret_cast<T*>(start + (i * sizeof(T)));
            freeList_.push_back(ptr);
        }
    }

    // We store raw bytes (char) to prevent the vector from trying to 
    // construct/move/copy Entities automatically.
    std::vector<char> poolData_;       
    std::vector<T*> freeList_;      
};