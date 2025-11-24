#pragma once

#include "src/debug_system.h"
#include <string>

/**
 * @file debug_config.h
 * @brief Debug configuration settings for the client-server architecture
 *
 * This file contains various debug flags and settings that can be toggled
 * to enable/disable different types of debugging and logging.
 */

// Debug level settings (0 = off, 1 = minimal, 2 = normal, 3 = verbose)
#define DEBUG_LEVEL_NETWORK 0
#define DEBUG_LEVEL_ENTITY 0
#define DEBUG_LEVEL_MEMORY 0
#define DEBUG_LEVEL_THREAD 0
#define DEBUG_LEVEL_PHYSICS 0
#define DEBUG_LEVEL_RENDER 0

// Enable/disable specific debug features
#define ENABLE_MEMORY_TRACKING 0
#define ENABLE_ENTITY_TRACKING 0
#define ENABLE_NETWORK_TRACKING 0
#define ENABLE_THREAD_TRACKING 0
#define ENABLE_PERFORMANCE_TRACKING 0
#define ENABLE_CRASH_HANDLER 0

// Memory debugging
#define ENABLE_MEMORY_VALIDATION 1
#define ENABLE_LEAK_DETECTION 1
#define ENABLE_POINTER_VALIDATION 1

// Entity debugging
#define ENABLE_ENTITY_ID_VALIDATION 1
#define ENABLE_ENTITY_LIFECYCLE_TRACKING 1
#define ENABLE_ENTITY_ACCESS_TRACKING 1

// Network debugging
#define ENABLE_NETWORK_MESSAGE_LOGGING 1
#define ENABLE_NETWORK_ERROR_TRACKING 1
#define ENABLE_NETWORK_PERFORMANCE_TRACKING 1

// Thread debugging
#define ENABLE_MUTEX_DEADLOCK_DETECTION 1
#define ENABLE_THREAD_LIFECYCLE_TRACKING 1

// Performance debugging
#define ENABLE_FRAME_TIME_TRACKING 1
#define ENABLE_UPDATE_TIME_TRACKING 1
#define ENABLE_RENDER_TIME_TRACKING 1

// Crash debugging
#define ENABLE_STACK_TRACE_ON_CRASH 1
#define ENABLE_MEMORY_DUMP_ON_CRASH 1

// Log file settings
#define DEBUG_LOG_FILE "debug.log"
#define MAX_LOG_FILE_SIZE (10 * 1024 * 1024) // 10MB
#define LOG_ROTATION_ENABLED 1

// Network timeout settings (in milliseconds)
#define NETWORK_TIMEOUT_DEFAULT 5000
#define NETWORK_TIMEOUT_CONNECTION 10000
#define NETWORK_TIMEOUT_MESSAGE 1000

// Entity validation settings
#define MAX_ENTITIES_PER_FRAME 1000
#define ENTITY_VALIDATION_INTERVAL 100 // frames

// Memory validation settings
#define MEMORY_VALIDATION_INTERVAL 1000 // frames
#define MAX_MEMORY_ALLOCATIONS 100000

// Performance monitoring settings
#define PERFORMANCE_SAMPLE_COUNT 100
#define PERFORMANCE_REPORT_INTERVAL 1000 // frames

// Debug assertion settings
#define ENABLE_DEBUG_ASSERTIONS 1
#define ASSERT_BREAK_ON_FAILURE 0 // Set to 1 to break into debugger

// Conditional compilation macros
#if ENABLE_MEMORY_TRACKING
#define MEMORY_DEBUG(x) x
#else
#define MEMORY_DEBUG(x)
#endif

#if ENABLE_ENTITY_TRACKING
#define ENTITY_DEBUG(x) x
#else
#define ENTITY_DEBUG(x)
#endif

#if ENABLE_NETWORK_TRACKING
#define NETWORK_DEBUG(x) x
#else
#define NETWORK_DEBUG(x)
#endif

#if ENABLE_THREAD_TRACKING
#define THREAD_DEBUG(x) x
#else
#define THREAD_DEBUG(x)
#endif

#if ENABLE_PERFORMANCE_TRACKING
#define PERFORMANCE_DEBUG(x) x
#else
#define PERFORMANCE_DEBUG(x)
#endif

// Debug level macros
#if DEBUG_LEVEL_NETWORK >= 2
#define NETWORK_VERBOSE(x) x
#else
#define NETWORK_VERBOSE(x)
#endif

#if DEBUG_LEVEL_ENTITY >= 2
#define ENTITY_VERBOSE(x) x
#else
#define ENTITY_VERBOSE(x)
#endif

#if DEBUG_LEVEL_MEMORY >= 2
#define MEMORY_VERBOSE(x) x
#else
#define MEMORY_VERBOSE(x)
#endif

// Common debug patterns
#define DEBUG_FUNCTION_ENTRY(component, function)                              \
    DEBUG_LOG(component, "Entering " + std::string(function))

#define DEBUG_FUNCTION_EXIT(component, function)                               \
    DEBUG_LOG(component, "Exiting " + std::string(function))

#define DEBUG_FUNCTION_CALL(component, function, args)                         \
    DEBUG_LOG(component, "Calling " + std::string(function) +                  \
                             " with args: " + std::string(args))

#define DEBUG_RETURN_VALUE(component, function, value)                         \
    DEBUG_LOG(component, "Returning from " + std::string(function) +           \
                             " with value: " + std::to_string(value))

// Error handling macros
#define DEBUG_ERROR_RETURN(component, message, return_value)                   \
    do {                                                                       \
        ERROR_LOG(component, message);                                         \
        return return_value;                                                   \
    } while (0)

#define DEBUG_ERROR_THROW(component, message)                                  \
    do {                                                                       \
        ERROR_LOG(component, message);                                         \
        throw std::runtime_error(message);                                     \
    } while (0)

// Validation macros
#define DEBUG_VALIDATE_POINTER(ptr, component)                                 \
    do {                                                                       \
        if (ptr == nullptr) {                                                  \
            ERROR_LOG(component, "NULL pointer validation failed");            \
            return;                                                            \
        }                                                                      \
    } while (0)

#define DEBUG_VALIDATE_ENTITY_ID(id, component)                                \
    do {                                                                       \
        if (!id.isValid()) {                                                   \
            ERROR_LOG(component,                                               \
                      "Invalid EntityID validation failed: index=" +           \
                          std::to_string(id.index) +                           \
                          " generation=" + std::to_string(id.generation));     \
            return;                                                            \
        }                                                                      \
    } while (0)

// Performance macros
#define DEBUG_PERFORMANCE_START(name) START_TIMER(name)

#define DEBUG_PERFORMANCE_END(name) END_TIMER(name)

#define DEBUG_PERFORMANCE_SCOPE(name) PerformanceScope _perf_scope(name)

// Helper class for performance scoping
class PerformanceScope {
  public:
    PerformanceScope(const std::string &name) : name_(name) {
        START_TIMER(name_);
    }
    ~PerformanceScope() { END_TIMER(name_); }

  private:
    std::string name_;
};
