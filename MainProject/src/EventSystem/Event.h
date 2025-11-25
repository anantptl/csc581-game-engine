//
// Created by eh396 on 11/13/25.
//

#pragma once

#include <string>
#include <unordered_map>
#include <variant>
#include <optional>
#include "../data_structs.h"

// Forward declare your engine entity type.
struct Entity;

/**
 * @brief Type-safe union for event parameter values.
 *
 * Holds one of:
 *  - std::monostate (no value / default)
 *  - int
 *  - float
 *  - bool
 *  - std::string
 *  - Entity*
 */
using EventParam = std::variant<
    std::monostate,
    int,
    float,
    bool,
    std::string,
    Entity*,
    SDL_FPoint,
    __uint128_t,
    uint32_t,
    FloatPair
>;

/**
 * @brief Generic event: type string + parameter map.
 *
 * Examples:
 *  Event e("GUNSHOT_EVENT");
 *  e.setInt("size", 31);
 *  e.setEntity("shooter", &entity);
 *  e.setBool("loud", true);
 */
class Event {
public:
    using ParameterMap = std::unordered_map<std::string, EventParam>;

    Event() = default;

    /// Construct with type name.
    explicit Event(const int& typeName)
        : eventType(typeName) {}

    /// Construct with move.
    explicit Event(int&& typeName)
        : eventType(std::move(typeName)) {}

    // Type name

    /// @return event type string, e.g. "GUNSHOT_EVENT".
    const int& type() const noexcept { return eventType; }

    /// Change event type string.
    void setType(const int& typeName) { eventType = typeName; }

    // Parameter setters

    /// Generic setter: infers type into the variant.
    template <typename T>
    void setParam(const std::string& name, T&& value) {
        m_params[name] = EventParam(std::forward<T>(value));
    }

    // Convenience wrappers

    void setInt   (const std::string& name, int v)              { m_params[name] = EventParam(v); }
    void setFloat (const std::string& name, float v)            { m_params[name] = EventParam(v); }
    void setBool  (const std::string& name, bool v)             { m_params[name] = EventParam(v); }
    void setString(const std::string& name, const std::string& v) { m_params[name] = EventParam(v); }
    void setEntity(const std::string& name, Entity* e)          { m_params[name] = EventParam(e); }
    void setSDL_FPoint(const std::string& name, SDL_FPoint f) {m_params[name] = EventParam(f);}
    void setUUID  (const std::string& name, __uint128_t u) {m_params[name] = EventParam(u);}
    void setUInt32 (const std::string& name, uint32_t u) {m_params[name] = EventParam(u);}
    void setFloatPair (const std::string& name, FloatPair f) {m_params[name] = EventParam(f);};

    // Parameter queries

    bool hasParam(const std::string& name) const {
        return m_params.find(name) != m_params.end();
    }

    const ParameterMap& params() const noexcept { return m_params; }
    ParameterMap&       params()       noexcept { return m_params; }

    /// grab raw event params for custom management if desired
    const EventParam* getRaw(const std::string& name) const {
        auto it = m_params.find(name);
        if (it == m_params.end()) return nullptr;
        return &it->second;
    }

    EventParam* getRaw(const std::string& name) {
        auto it = m_params.find(name);
        if (it == m_params.end()) return nullptr;
        return &it->second;
    }

    /**
     * @brief Try to get parameter as type T.
     *
     * @tparam T expected type (int, float, bool, std::string, Entity*).
     * @param name parameter name.
     * @return std::optional<T> with value if present and correct type, else empty.
     */
    template <typename T>
    std::optional<T> getAs(const std::string& name) const {
        auto it = m_params.find(name);
        if (it == m_params.end()) return std::nullopt;

        const EventParam& p = it->second;
        if (std::holds_alternative<T>(p)) {
            return std::get<T>(p);
        }
        return std::nullopt; // wrong type
    }

    /**
     * @brief Get parameter as T or a default.
     *
     * @tparam T expected type.
     * @param name parameter name.
     * @param defaultVal value to return if missing or wrong type.
     */
    template <typename T>
    T getOr(const std::string& name, const T& defaultVal) const {
        auto opt = getAs<T>(name);
        if (opt.has_value()) return *opt;
        return defaultVal;
    }
    
    float timestamp;

private:
    int   eventType;
    ParameterMap  m_params;
};
