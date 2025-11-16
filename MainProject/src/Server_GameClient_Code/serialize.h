/**
 * @file serialize.h
 */

#pragma once

#include <vector>
#include <charconv> // For C++17, otherwise use memcpy
#include <cstring>  // For memcpy

#include "../network_structs.h"

// Helper to append any simple data type (int, float, bool, etc.) to a byte buffer
template<typename T>
void appendToBuffer(std::vector<char>& buffer, const T& value) {
    const char* ptr = reinterpret_cast<const char*>(&value);
    buffer.insert(buffer.end(), ptr, ptr + sizeof(T));
}

// Helper to read any simple data type from a byte buffer, advancing an offset
template<typename T>
T readFromBuffer(const std::vector<char>& buffer, size_t& offset) {
    T value;
    std::memcpy(&value, buffer.data() + offset, sizeof(T));
    offset += sizeof(T);
    return value;
}

inline void serializeNetStruct(std::vector<char>& buffer, const NetStruct& ns) {
    appendToBuffer(buffer, ns.ownerClientId);
    appendToBuffer(buffer, ns.position);
    appendToBuffer(buffer, ns.velocity);
    appendToBuffer(buffer, ns.scaling);
    appendToBuffer(buffer, ns.textureId);
    appendToBuffer(buffer, ns.framesInTexture);
    appendToBuffer(buffer, ns.physicsApplied);
    appendToBuffer(buffer, ns.gravityApplied);
    appendToBuffer(buffer, ns.isActive);
    appendToBuffer(buffer, ns.uuid);
}

inline void deserializeNetStruct(const std::vector<char>& buffer, size_t& offset, NetStruct& ns) {
    ns.ownerClientId = readFromBuffer<int32_t>(buffer, offset);
    ns.position = readFromBuffer<FloatPair>(buffer, offset);
    ns.velocity = readFromBuffer<FloatPair>(buffer, offset);
    ns.scaling = readFromBuffer<FloatPair>(buffer, offset);
    ns.textureId = readFromBuffer<int32_t>(buffer, offset);
    ns.framesInTexture = readFromBuffer<int32_t>(buffer, offset);
    ns.physicsApplied = readFromBuffer<uint8_t>(buffer, offset);
    ns.gravityApplied = readFromBuffer<uint8_t>(buffer, offset);
    ns.isActive = readFromBuffer<uint8_t>(buffer, offset);
    ns.uuid = readFromBuffer<__uint128_t>(buffer, offset);
}

inline std::vector<char> serializeServerState(const ServerState& state) {
    std::vector<char> buffer;

    // ServerState Metadata
    appendToBuffer(buffer, state.timestamp);
    appendToBuffer(buffer, state.clientID);

    // NetStruct Metadata
    uint32_t entityCount = static_cast<uint32_t>(state.entities.size());
    appendToBuffer(buffer, entityCount);

    // Add the NetStructs to the buffer
    for (const NetStruct& ns : state.entities) {
        serializeNetStruct(buffer, ns);
    }
    return buffer;
}

inline void deserializeServerState(const std::vector<char>& buffer, ServerState& state) {
    size_t offset = 0;
        
    // Read metadata
    state.timestamp = readFromBuffer<uint64_t>(buffer, offset);
    state.clientID = readFromBuffer<int>(buffer, offset);
    
    // Read the number of entities
    uint32_t entityCount = readFromBuffer<uint32_t>(buffer, offset);
    
    // Read in the entities
    state.entities.clear();
    state.entities.reserve(entityCount);
    for (uint32_t i = 0; i < entityCount; ++i) {
        NetStruct entity;
        deserializeNetStruct(buffer, offset, entity);
        state.entities.push_back(entity);
    }
}

// Debug function
inline void printDeserializedState(const ServerState& state) {
    // Print a clear header
    std::cout << "=======================================\n";
    std::cout << "--- FRAME " << state.timestamp << " ---\n";
    std::cout << "  ClientID: " << state.clientID << "\n";
    std::cout << "  Entity Count: " << state.entities.size() << "\n";
    std::cout << "---------------------------------------\n";

    // Loop through and print each entity
    for (size_t i = 0; i < state.entities.size(); ++i) {
        const NetStruct& ns = state.entities[i];
        
        std::cout << "  Entity " << i << " (Owner: " << ns.ownerClientId << ")\n";
        std::cout << "    - Pos: (" << ns.position.x << ", " << ns.position.y << ")\n";
        std::cout << "    - Vel: (" << ns.velocity.x << ", " << ns.velocity.y << ")\n";
        std::cout << "    - TexID: " << ns.textureId << "\n";
        std::cout << "    - Frames In Texture: " << ns.framesInTexture << "\n";
        // We cast uint8_t to int so it prints as a number (0 or 1)
        // instead of a character
        std::cout << "    - Active: " << static_cast<int>(ns.isActive) << "\n";
        std::cout << "    - Physics: " << static_cast<int>(ns.physicsApplied) << "\n";
        std::cout << "    - Gravity: " << static_cast<int>(ns.gravityApplied) << "\n";
        
        // Note: __uint128_t (ns.uuid) cannot be printed directly by std::cout,
        // but the fields above are usually enough for debugging.
    }
    
    std::cout << "=======================================\n\n";
}