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
    enum LogLevel {
        DEBUG_LEVEL = 0,
        INFO_LEVEL = 1,
        WARNING_LEVEL = 2,
        ERROR_LEVEL = 3,
        CRITICAL_LEVEL = 4
    };

    static DebugSystem &getInstance() {
        static DebugSystem instance;
        return instance;
    }

    // Logging functions
    static void log(LogLevel level, const std::string &component,
                    const std::string &message);
    static void debug(const std::string &component, const std::string &message);
    static void info(const std::string &component, const std::string &message);
    static void warning(const std::string &component,
                        const std::string &message);
    static void error(const std::string &component, const std::string &message);
    static void critical(const std::string &component,
                         const std::string &message);

    // Memory tracking
    static void trackAllocation(const std::string &type, size_t size,
                                void *ptr);
    static void trackDeallocation(const std::string &type, void *ptr);
    static void printMemoryStats();

    // Entity tracking
    static void trackEntityCreation(const std::string &entityType,
                                    void *entityPtr);
    static void trackEntityDestruction(const std::string &entityType,
                                       void *entityPtr);
    static void trackEntityAccess(const std::string &operation,
                                  void *entityPtr);

    // Network tracking
    static void trackNetworkMessage(const std::string &direction,
                                    const std::string &messageType,
                                    size_t size);
    static void trackNetworkError(const std::string &operation,
                                  const std::string &errorMsg);

    // Thread tracking
    static void trackThreadStart(const std::string &threadName);
    static void trackThreadEnd(const std::string &threadName);
    static void trackMutexLock(const std::string &mutexName);
    static void trackMutexUnlock(const std::string &mutexName);

    // Performance tracking
    static void startTimer(const std::string &timerName);
    static void endTimer(const std::string &timerName);
    static void printPerformanceStats();

    // Crash handling
    static void setupCrashHandler();
    static void handleCrash(int signal);

    // Initialization and cleanup
    static void initialize();
    static void shutdown();

  private:
    DebugSystem();
    ~DebugSystem();

    void logInternal(LogLevel level, const std::string &component,
                     const std::string &message);
    std::string getTimestamp();
    std::string getLogLevelString(LogLevel level);
    void writeToFile(const std::string &message);

    // Internal tracking methods
    void trackAllocationInternal(const std::string &type, size_t size,
                                 void *ptr);
    void trackDeallocationInternal(const std::string &type, void *ptr);
    void printMemoryStatsInternal();
    void trackEntityCreationInternal(const std::string &entityType,
                                     void *entityPtr);
    void trackEntityDestructionInternal(const std::string &entityType,
                                        void *entityPtr);
    void trackEntityAccessInternal(const std::string &operation,
                                   void *entityPtr);
    void startTimerInternal(const std::string &timerName);
    void endTimerInternal(const std::string &timerName);
    void printPerformanceStatsInternal();

    std::ofstream logFile_;
    std::mutex logMutex_;
    std::mutex initMutex_;
    std::atomic<bool> initialized_;

    // Memory tracking
    std::mutex memoryMutex_;
    std::map<std::string, size_t> allocationCounts_;
    std::map<std::string, size_t> allocationSizes_;
    std::map<void *, std::string> activeAllocations_;

    // Entity tracking
    std::mutex entityMutex_;
    std::map<void *, std::string> activeEntities_;
    std::map<std::string, size_t> entityCounts_;

    // Performance tracking
    std::mutex timerMutex_;
    std::map<std::string, std::chrono::high_resolution_clock::time_point>
        activeTimers_;
    std::map<std::string, std::vector<double>> timerResults_;
};

// Convenience macros
#define DEBUG_LOG(component, message) DebugSystem::debug(component, message)
#define INFO_LOG(component, message) DebugSystem::info(component, message)
#define WARNING_LOG(component, message) DebugSystem::warning(component, message)
#define ERROR_LOG(component, message) DebugSystem::error(component, message)
#define CRITICAL_LOG(component, message)                                       \
    DebugSystem::critical(component, message)

#define TRACK_ALLOCATION(type, size, ptr)                                      \
    DebugSystem::trackAllocation(type, size, ptr)
#define TRACK_DEALLOCATION(type, ptr) DebugSystem::trackDeallocation(type, ptr)

#define TRACK_ENTITY_CREATION(type, ptr)                                       \
    DebugSystem::trackEntityCreation(type, ptr)
#define TRACK_ENTITY_DESTRUCTION(type, ptr)                                    \
    DebugSystem::trackEntityDestruction(type, ptr)
#define TRACK_ENTITY_ACCESS(op, ptr) DebugSystem::trackEntityAccess(op, ptr)

#define TRACK_NETWORK_MSG(direction, type, size)                               \
    DebugSystem::trackNetworkMessage(direction, type, size)
#define TRACK_NETWORK_ERROR(op, error) DebugSystem::trackNetworkError(op, error)

#define TRACK_THREAD_START(name) DebugSystem::trackThreadStart(name)
#define TRACK_THREAD_END(name) DebugSystem::trackThreadEnd(name)

#define TRACK_MUTEX_LOCK(name) DebugSystem::trackMutexLock(name)
#define TRACK_MUTEX_UNLOCK(name) DebugSystem::trackMutexUnlock(name)

#define START_TIMER(name) DebugSystem::startTimer(name)
#define END_TIMER(name) DebugSystem::endTimer(name)

// Assertion with logging
#define DEBUG_ASSERT(condition, component, message)                            \
    do {                                                                       \
        if (!(condition)) {                                                    \
            CRITICAL_LOG(component,                                            \
                         "ASSERTION FAILED: " + std::string(message));         \
            assert(condition);                                                 \
        }                                                                      \
    } while (0)

// Memory validation
#define VALIDATE_POINTER(ptr, component)                                       \
    do {                                                                       \
        if (ptr == nullptr) {                                                  \
            ERROR_LOG(component, "NULL POINTER ACCESS ATTEMPTED");             \
            return;                                                            \
        }                                                                      \
    } while (0)

#define VALIDATE_POINTER_RETURN(ptr, component, return_value)                  \
    do {                                                                       \
        if (ptr == nullptr) {                                                  \
            ERROR_LOG(component, "NULL POINTER ACCESS ATTEMPTED");             \
            return return_value;                                               \
        }                                                                      \
    } while (0)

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