// this file was created with heavy AI Assistance

#pragma once
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>

/**
 * @struct EntityID
 * @brief Unique identifier for entities using index and generation
 *
 * Combines a 24-bit index (16M entities max) with an 8-bit generation
 * counter to prevent use-after-free errors. When an entity is destroyed,
 * its generation is incremented, making old EntityIDs invalid.
 */
struct EntityID {
    uint32_t generation; //dependent per client
    uint32_t index; //dependent per client
    /**
     * @brief Default constructor creates invalid EntityID
     */
    EntityID() : generation(0), index(0) {}

    EntityID(const EntityID &other) = default;

    EntityID(EntityID &&other) noexcept = default;
    EntityID& operator=(const EntityID&) = default;
    EntityID& operator=(EntityID&&) noexcept = default;

    /**
     * @brief Constructor with explicit index and generation
     * @param idx Entity slot index
     * @param gen Generation counter
     */
    EntityID(int idx, int gen) : index(idx), generation(gen) {}

    /**
     * @brief Check if this EntityID is valid (generation > 0)
     * @return True if valid, false otherwise
     */
    bool isValid() const { return generation > 0; }

    /**
     * @brief Equality comparison
     * @param other EntityID to compare with
     * @return True if both index and generation match
     */
    bool operator==(const EntityID &other) const {
        return index == other.index && generation == other.generation;
    }

    /**
     * @brief Inequality comparison
     * @param other EntityID to compare with
     * @return True if index or generation differ
     */
    bool operator!=(const EntityID &other) const { return !(*this == other); }

    /**
     * @brief Less-than comparison for use in containers
     * @param other EntityID to compare with
     * @return True if this ID is less than other
     */
    bool operator<(const EntityID &other) const {
        if (index != other.index)
            return index < other.index;
        return generation < other.generation;
    }

};

struct EntityIDHasher {
    std::size_t operator()(const EntityID& id) const noexcept {
        // simple 64-bit mix
        uint64_t v = (static_cast<uint64_t>(id.generation) << 32) | id.index;
        v ^= v >> 33;
        v *= 0xff51afd7ed558ccdULL;
        v ^= v >> 33;
        v *= 0xc4ceb9fe1a85ec53ULL;
        v ^= v >> 33;
        return static_cast<std::size_t>(v);
    }
};

/**
 * @brief Stream operator for EntityID
 * @param os Output stream
 * @param id EntityID to output
 * @return Reference to output stream
 */
inline std::ostream &operator<<(std::ostream &os, const EntityID &id) {
    os << "EntityID(" << id.index << ", " << static_cast<int>(id.generation)
       << ")";
    return os;
}
