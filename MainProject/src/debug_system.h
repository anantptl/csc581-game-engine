// this file was created with heavy AI Assistance

#pragma once
#include <atomic>
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <signal.h>
#include <string>
#include <vector>

// Linux-specific includes for stack trace functionality
#ifdef __linux__
#include <execinfo.h>
#include <unistd.h>
#endif

/**
 * @class DebugSystem
 * @brief Comprehensive debug logging and crash detection system
 *
 * Provides thread-safe logging, memory tracking, crash handlers,
 * and performance monitoring for debugging client-server issues.
 */
class DebugSystem {
  public:
    /**
     * @enum LogLevel
     * @brief Severity levels for log messages.
     */
    enum LogLevel {
        DEBUG_LEVEL = 0,
        INFO_LEVEL = 1,
        WARNING_LEVEL = 2,
        ERROR_LEVEL = 3,
        CRITICAL_LEVEL = 4
    };

    /**
     * @brief Access the singleton instance of the debug system.
     * @return Reference to the single `DebugSystem` instance.
     */
    static DebugSystem &getInstance() {
        static DebugSystem instance;
        return instance;
    }

    /**
     * @name Logging
     * @brief Thread-safe logging utilities.
     * @{
     */
    /**
     * @brief Log a message with a specific severity and component tag.
     * @param level Severity level.
     * @param component Subsystem/component name.
     * @param message Message to record.
     */
    static void log(LogLevel level, const std::string &component,
                    const std::string &message);
    /**
     * @brief Log a debug message.
     * @param component Subsystem/component name.
     * @param message Message to record.
     */
    static void debug(const std::string &component, const std::string &message);
    /**
     * @brief Log an informational message.
     * @param component Subsystem/component name.
     * @param message Message to record.
     */
    static void info(const std::string &component, const std::string &message);
    /**
     * @brief Log a warning message.
     * @param component Subsystem/component name.
     * @param message Message to record.
     */
    static void warning(const std::string &component,
                        const std::string &message);
    /**
     * @brief Log an error message.
     * @param component Subsystem/component name.
     * @param message Message to record.
     */
    static void error(const std::string &component, const std::string &message);
    /**
     * @brief Log a critical message.
     * @param component Subsystem/component name.
     * @param message Message to record.
     */
    static void critical(const std::string &component,
                         const std::string &message);
    /** @} */

    /**
     * @name Memory Tracking
     * @brief Track allocations and deallocations.
     * @{
     */
    /**
     * @brief Record an allocation event.
     * @param type Type/category of the allocation.
     * @param size Size in bytes.
     * @param ptr Pointer returned by allocator.
     */
    static void trackAllocation(const std::string &type, size_t size,
                                void *ptr);
    /**
     * @brief Record a deallocation event.
     * @param type Type/category of the allocation.
     * @param ptr Pointer being freed.
     */
    static void trackDeallocation(const std::string &type, void *ptr);
    /**
     * @brief Print current memory statistics to the log.
     */
    static void printMemoryStats();
    /** @} */

    /**
     * @name Entity Tracking
     * @brief Track entity lifecycle and access patterns.
     * @{
     */
    /**
     * @brief Record creation of an entity.
     * @param entityType Logical entity type name.
     * @param entityPtr Pointer to the entity instance.
     */
    static void trackEntityCreation(const std::string &entityType,
                                    void *entityPtr);
    /**
     * @brief Record destruction of an entity.
     * @param entityType Logical entity type name.
     * @param entityPtr Pointer to the entity instance.
     */
    static void trackEntityDestruction(const std::string &entityType,
                                       void *entityPtr);
    /**
     * @brief Record an access operation on an entity.
     * @param operation Operation description (e.g., read, write).
     * @param entityPtr Pointer to the entity instance.
     */
    static void trackEntityAccess(const std::string &operation,
                                  void *entityPtr);
    /** @} */

    /**
     * @name Network Tracking
     * @brief Track network messages and errors.
     * @{
     */
    /**
     * @brief Record a network message.
     * @param direction "send" or "recv" direction.
     * @param messageType Message type/category.
     * @param size Size in bytes.
     */
    static void trackNetworkMessage(const std::string &direction,
                                    const std::string &messageType,
                                    size_t size);
    /**
     * @brief Record a network error.
     * @param operation Operation name (e.g., connect, send).
     * @param errorMsg Error description.
     */
    static void trackNetworkError(const std::string &operation,
                                  const std::string &errorMsg);
    /** @} */

    /**
     * @name Thread Tracking
     * @brief Track thread lifecycle and synchronization.
     * @{
     */
    /**
     * @brief Record the start of a thread.
     * @param threadName Name/identifier of the thread.
     */
    static void trackThreadStart(const std::string &threadName);
    /**
     * @brief Record the end of a thread.
     * @param threadName Name/identifier of the thread.
     */
    static void trackThreadEnd(const std::string &threadName);
    /**
     * @brief Record a mutex lock event.
     * @param mutexName Name/identifier of the mutex.
     */
    static void trackMutexLock(const std::string &mutexName);
    /**
     * @brief Record a mutex unlock event.
     * @param mutexName Name/identifier of the mutex.
     */
    static void trackMutexUnlock(const std::string &mutexName);
    /** @} */

    /**
     * @name Performance Tracking
     * @brief Time and report critical code sections.
     * @{
     */
    /**
     * @brief Start a named timer.
     * @param timerName Logical name of the timer.
     */
    static void startTimer(const std::string &timerName);
    /**
     * @brief End a named timer and record elapsed time.
     * @param timerName Logical name of the timer.
     */
    static void endTimer(const std::string &timerName);
    /**
     * @brief Print collected performance statistics to the log.
     */
    static void printPerformanceStats();
    /** @} */

    /**
     * @name Crash Handling
     * @brief Install and react to process crash signals.
     * @{
     */
    /**
     * @brief Install platform-appropriate crash/abort signal handlers.
     */
    static void setupCrashHandler();
    /**
     * @brief Crash signal handler entry point.
     * @param signal Signal number received.
     */
    static void handleCrash(int signal);
    /** @} */

    /**
     * @name Lifecycle
     * @brief Initialize and shut down the debug system.
     * @{
     */
    /**
     * @brief Initialize the debug system (idempotent).
     */
    static void initialize();
    /**
     * @brief Shutdown the debug system and flush resources.
     */
    static void shutdown();
    /** @} */
    /** @brief Indicates whether the system is initialized. */
    std::atomic<bool> initialized_;
  private:
    /**
     * @brief Private constructor for singleton pattern.
     */
    DebugSystem();
    /**
     * @brief Destructor flushes and releases resources.
     */
    ~DebugSystem();

    /**
     * @brief Internal logging implementation.
     */
    void logInternal(LogLevel level, const std::string &component,
                     const std::string &message);
    /**
     * @brief Generate an ISO-8601-like timestamp string.
     */
    std::string getTimestamp();
    /**
     * @brief Convert a log level to a string representation.
     */
    std::string getLogLevelString(LogLevel level);
    /**
     * @brief Append a message to the current log file.
     */
    void writeToFile(const std::string &message);

    // Internal tracking methods
    /** @brief Internal allocation tracking. */
    void trackAllocationInternal(const std::string &type, size_t size,
                                 void *ptr);
    /** @brief Internal deallocation tracking. */
    void trackDeallocationInternal(const std::string &type, void *ptr);
    /** @brief Internal memory stats reporting. */
    void printMemoryStatsInternal();
    /** @brief Internal entity creation tracking. */
    void trackEntityCreationInternal(const std::string &entityType,
                                     void *entityPtr);
    /** @brief Internal entity destruction tracking. */
    void trackEntityDestructionInternal(const std::string &entityType,
                                        void *entityPtr);
    /** @brief Internal entity access tracking. */
    void trackEntityAccessInternal(const std::string &operation,
                                   void *entityPtr);
    /** @brief Internal timer start. */
    void startTimerInternal(const std::string &timerName);
    /** @brief Internal timer end. */
    void endTimerInternal(const std::string &timerName);
    /** @brief Internal performance stats reporting. */
    //void printPerformanceStatsInternal();

    /** @brief Log file stream. */
    std::ofstream logFile_;
    /** @brief Mutex protecting log operations. */
    std::mutex logMutex_;
    /** @brief Mutex protecting initialization. */
    std::mutex initMutex_;

    // Memory tracking
    /** @brief Mutex protecting memory tracking structures. */
    std::mutex memoryMutex_;
    /** @brief Count of allocations by type. */
    std::map<std::string, size_t> allocationCounts_;
    /** @brief Total allocated bytes by type. */
    std::map<std::string, size_t> allocationSizes_;
    /** @brief Active allocation map from pointer to type. */
    std::map<void *, std::string> activeAllocations_;

    // Entity tracking
    /** @brief Mutex protecting entity tracking structures. */
    std::mutex entityMutex_;
    /** @brief Active entities by pointer. */
    std::map<void *, std::string> activeEntities_;
    /** @brief Entity counts by type. */
    std::map<std::string, size_t> entityCounts_;

    // Performance tracking
    /** @brief Mutex protecting timer data. */
    std::mutex timerMutex_;
    std::map<std::string, std::chrono::high_resolution_clock::time_point>
        activeTimers_;
    std::map<std::string, std::vector<double>> timerResults_;
};

// Convenience macros
/**
 * @brief Shorthand macros for common logging calls.
 */
#define DEBUG_LOG(component, message) DebugSystem::debug(component, message)
#define INFO_LOG(component, message) DebugSystem::info(component, message)
#define WARNING_LOG(component, message) DebugSystem::warning(component, message)
#define ERROR_LOG(component, message) DebugSystem::error(component, message)
#define CRITICAL_LOG(component, message)                                       \
    DebugSystem::critical(component, message)

/**
 * @brief Macros to record memory allocations/deallocations.
 */
#define TRACK_ALLOCATION(type, size, ptr)                                      \
    DebugSystem::trackAllocation(type, size, ptr)
#define TRACK_DEALLOCATION(type, ptr) DebugSystem::trackDeallocation(type, ptr)

/**
 * @brief Macros to record entity lifecycle and access.
 */
#define TRACK_ENTITY_CREATION(type, ptr)                                       \
    DebugSystem::trackEntityCreation(type, ptr)
#define TRACK_ENTITY_DESTRUCTION(type, ptr)                                    \
    DebugSystem::trackEntityDestruction(type, ptr)
#define TRACK_ENTITY_ACCESS(op, ptr) DebugSystem::trackEntityAccess(op, ptr)

/**
 * @brief Macros to record network activity and errors.
 */
#define TRACK_NETWORK_MSG(direction, type, size)                               \
    DebugSystem::trackNetworkMessage(direction, type, size)
#define TRACK_NETWORK_ERROR(op, error) DebugSystem::trackNetworkError(op, error)

/**
 * @brief Macros to record thread lifecycle and mutex events.
 */
#define TRACK_THREAD_START(name) DebugSystem::trackThreadStart(name)
#define TRACK_THREAD_END(name) DebugSystem::trackThreadEnd(name)

#define TRACK_MUTEX_LOCK(name) DebugSystem::trackMutexLock(name)
#define TRACK_MUTEX_UNLOCK(name) DebugSystem::trackMutexUnlock(name)

/**
 * @brief Macros to measure named timed sections.
 */
#define START_TIMER(name) DebugSystem::startTimer(name)
#define END_TIMER(name) DebugSystem::endTimer(name)

// Assertion with logging
/**
 * @brief Assert a condition; on failure, log a critical message and assert.
 * @param condition Boolean condition to validate.
 * @param component Subsystem/component name.
 * @param message Message to include in the failure log.
 */
#define DEBUG_ASSERT(condition, component, message)                            \
    do {                                                                       \
        if (!(condition)) {                                                    \
            CRITICAL_LOG(component,                                            \
                         "ASSERTION FAILED: " + std::string(message));         \
            assert(condition);                                                 \
        }                                                                      \
    } while (0)

// Memory validation
/**
 * @brief Validate pointer is non-null; on null, log error and early-return.
 * @param ptr Pointer to validate.
 * @param component Subsystem/component name.
 */
#define VALIDATE_POINTER(ptr, component)                                       \
    do {                                                                       \
        if (ptr == nullptr) {                                                  \
            ERROR_LOG(component, "NULL POINTER ACCESS ATTEMPTED");             \
            return;                                                            \
        }                                                                      \
    } while (0)

/**
 * @brief Validate pointer is non-null; on null, log error and return value.
 * @param ptr Pointer to validate.
 * @param component Subsystem/component name.
 * @param return_value Value to return when null.
 */
#define VALIDATE_POINTER_RETURN(ptr, component, return_value)                  \
    do {                                                                       \
        if (ptr == nullptr) {                                                  \
            ERROR_LOG(component, "NULL POINTER ACCESS ATTEMPTED");             \
            return return_value;                                               \
        }                                                                      \
    } while (0)

/**
 * @brief Validate entity ID; on invalid, log error and early-return.
 * @param id Entity identifier with `isValid()` API.
 * @param component Subsystem/component name.
 */
#define VALIDATE_ENTITY_ID(id, component)                                      \
    do {                                                                       \
        if (!id.isValid()) {                                                   \
            ERROR_LOG(component,                                               \
                      "INVALID ENTITY ID ACCESS: index=" +                     \
                          std::to_string(id.index) +                           \
                          " generation=" + std::to_string(id.generation));     \
            return;                                                            \
        }                                                                      \
    } while (0)

/**
 * @brief Validate entity ID; on invalid, log error and return value.
 * @param id Entity identifier with `isValid()` API.
 * @param component Subsystem/component name.
 * @param return_value Value to return when invalid.
 */
#define VALIDATE_ENTITY_ID_RETURN(id, component, return_value)                 \
    do {                                                                       \
        if (!id.isValid()) {                                                   \
            ERROR_LOG(component,                                               \
                      "INVALID ENTITY ID ACCESS: index=" +                     \
                          std::to_string(id.index) +                           \
                          " generation=" + std::to_string(id.generation));     \
            return return_value;                                               \
        }                                                                      \
    } while (0)