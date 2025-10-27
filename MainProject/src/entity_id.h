// this file was created with heavy AI Assistance

#pragma once
#include <cstddef>
#include <cstdint>
#include <iostream>

/**
 * @struct EntityID
 * @brief Unique identifier for entities using index and generation
 *
 * Combines a 24-bit index (16M entities max) with an 8-bit generation
 * counter to prevent use-after-free errors. When an entity is destroyed,
 * its generation is incremented, making old EntityIDs invalid.
 */
struct EntityID {
    uint32_t index : 24;     // Entity slot index (0 to 16,777,215)
    uint32_t generation : 8; // Generation counter (0 to 255)

    /**
     * @brief Default constructor creates invalid EntityID
     */
    EntityID() : index(0), generation(0) {}

    /**
     * @brief Constructor with explicit index and generation
     * @param idx Entity slot index
     * @param gen Generation counter
     */
    EntityID(uint32_t idx, uint32_t gen) : index(idx), generation(gen) {}

    /**
     * @brief Check if this EntityID is valid (generation > 0)
     * @return True if valid, false otherwise
     */
    bool isValid() const { return generation != 0; }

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

    /**
     * @brief Hash function for use in unordered containers
     * @return Hash value
     */
    size_t hash() const {
        return static_cast<size_t>(index) |
               (static_cast<size_t>(generation) << 24);
    }
};

/**
 * @brief Invalid EntityID constant
 */
const EntityID INVALID_ENTITY_ID = EntityID(0, 0);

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
