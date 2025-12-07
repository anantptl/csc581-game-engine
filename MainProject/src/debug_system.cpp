// this file was created with heavy AI Assistance

#include "debug_system.h"
#include <algorithm>
#include <iomanip>
#include <map>
#include <sstream>

DebugSystem::DebugSystem() : initialized_(false) {}

DebugSystem::~DebugSystem() { shutdown(); }

void DebugSystem::initialize() {
    auto &instance = getInstance();
    if (instance.initialized_.exchange(true)) {
        return;
    }

    // Open log file
    instance.logFile_.open("debug.log", std::ios::app);
    if (!instance.logFile_.is_open()) {
        std::cerr << "Failed to open debug log file" << std::endl;
        return;
    }

    // Setup crash handler
    setupCrashHandler();

    instance.logInternal(INFO_LEVEL, "DebugSystem", "Debug system initialized");
}

void DebugSystem::shutdown() {
    auto &instance = getInstance();
    if (!instance.initialized_.exchange(false)) {
        return;
    }

    instance.logInternal(INFO_LEVEL, "DebugSystem",
                         "Debug system shutting down");

    // Print final statistics
    printMemoryStats();
    printPerformanceStats();

    if (instance.logFile_.is_open()) {
        instance.logFile_.close();
    }
}

void DebugSystem::log(LogLevel level, const std::string &component,
                      const std::string &message) {
    auto &instance = getInstance();
    if (!instance.initialized_.load()) {
        std::lock_guard<std::mutex> lock(instance.initMutex_);
        if (!instance.initialized_.load()) {
            instance.initialize();
        }
    }
    instance.logInternal(level, component, message);
}

void DebugSystem::debug(const std::string &component,
                        const std::string &message) {
    log(DEBUG_LEVEL, component, message);
}

void DebugSystem::info(const std::string &component,
                       const std::string &message) {
    log(INFO_LEVEL, component, message);
}

void DebugSystem::warning(const std::string &component,
                          const std::string &message) {
    log(WARNING_LEVEL, component, message);
}

void DebugSystem::error(const std::string &component,
                        const std::string &message) {
    log(ERROR_LEVEL, component, message);
}

void DebugSystem::critical(const std::string &component,
                           const std::string &message) {
    log(CRITICAL_LEVEL, component, message);
}

void DebugSystem::logInternal(LogLevel level, const std::string &component,
                              const std::string &message) {
    std::lock_guard<std::mutex> lock(logMutex_);

    std::string timestamp = getTimestamp();
    std::string levelStr = getLogLevelString(level);
    std::string fullMessage =
        "[" + timestamp + "] [" + levelStr + "] [" + component + "] " + message;

    // Print to console
    std::cout << fullMessage << std::endl;

    // Write to file
    writeToFile(fullMessage);
}

std::string DebugSystem::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  now.time_since_epoch()) %
              1000;

    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

std::string DebugSystem::getLogLevelString(LogLevel level) {
    switch (level) {
    case DEBUG_LEVEL:
        return "DEBUG";
    case INFO_LEVEL:
        return "INFO";
    case WARNING_LEVEL:
        return "WARN";
    case ERROR_LEVEL:
        return "ERROR";
    case CRITICAL_LEVEL:
        return "CRIT";
    default:
        return "UNKNOWN";
    }
}

void DebugSystem::writeToFile(const std::string &message) {
    if (logFile_.is_open()) {
        logFile_ << message << std::endl;
        logFile_.flush();
    }
}

void DebugSystem::trackAllocation(const std::string &type, size_t size,
                                  void *ptr) {
    getInstance().trackAllocationInternal(type, size, ptr);
}

void DebugSystem::trackAllocationInternal(const std::string &type, size_t size,
                                          void *ptr) {
    std::lock_guard<std::mutex> lock(memoryMutex_);
    allocationCounts_[type]++;
    allocationSizes_[type] += size;
    activeAllocations_[ptr] = type;

    debug("Memory", "Allocated " + std::to_string(size) + " bytes of " + type +
                        " at " +
                        std::to_string(reinterpret_cast<uintptr_t>(ptr)));
}

void DebugSystem::trackDeallocation(const std::string &type, void *ptr) {
    getInstance().trackDeallocationInternal(type, ptr);
}

void DebugSystem::trackDeallocationInternal(const std::string &type,
                                            void *ptr) {
    std::lock_guard<std::mutex> lock(memoryMutex_);
    auto it = activeAllocations_.find(ptr);
    if (it != activeAllocations_.end()) {
        debug("Memory", "Deallocated " + it->second + " at " +
                            std::to_string(reinterpret_cast<uintptr_t>(ptr)));
        activeAllocations_.erase(it);
    } else {
        warning("Memory", "Attempted to deallocate unknown pointer " +
                              std::to_string(reinterpret_cast<uintptr_t>(ptr)));
    }
}

void DebugSystem::printMemoryStats() {
    //getInstance().printMemoryStatsInternal();
}

void DebugSystem::printMemoryStatsInternal() {
    std::lock_guard<std::mutex> lock(memoryMutex_);

    info("Memory", "=== MEMORY STATISTICS ===");
    for (const auto &pair : allocationCounts_) {
        const std::string &type = pair.first;
        size_t count = pair.second;
        size_t totalSize = allocationSizes_[type];
        info("Memory", type + ": " + std::to_string(count) + " allocations, " +
                           std::to_string(totalSize) + " bytes total");
    }

    if (!activeAllocations_.empty()) {
        warning("Memory",
                "LEAK DETECTED: " + std::to_string(activeAllocations_.size()) +
                    " allocations not deallocated");
        for (const auto &pair : activeAllocations_) {
            warning("Memory", "Leaked: " + pair.second + " at " +
                                  std::to_string(
                                      reinterpret_cast<uintptr_t>(pair.first)));
        }
    }
}

void DebugSystem::trackEntityCreation(const std::string &entityType,
                                      void *entityPtr) {
    getInstance().trackEntityCreationInternal(entityType, entityPtr);
}

void DebugSystem::trackEntityCreationInternal(const std::string &entityType,
                                              void *entityPtr) {
    std::lock_guard<std::mutex> lock(entityMutex_);
    activeEntities_[entityPtr] = entityType;
    entityCounts_[entityType]++;

    debug("Entity", "Created " + entityType + " at " +
                        std::to_string(reinterpret_cast<uintptr_t>(entityPtr)));
}

void DebugSystem::trackEntityDestruction(const std::string &entityType,
                                         void *entityPtr) {
    getInstance().trackEntityDestructionInternal(entityType, entityPtr);
}

void DebugSystem::trackEntityDestructionInternal(const std::string &entityType,
                                                 void *entityPtr) {
    std::lock_guard<std::mutex> lock(entityMutex_);
    auto it = activeEntities_.find(entityPtr);
    if (it != activeEntities_.end()) {
        debug("Entity",
              "Destroyed " + it->second + " at " +
                  std::to_string(reinterpret_cast<uintptr_t>(entityPtr)));
        activeEntities_.erase(it);
    } else {
        warning("Entity",
                "Attempted to destroy unknown entity at " +
                    std::to_string(reinterpret_cast<uintptr_t>(entityPtr)));
    }
}

void DebugSystem::trackEntityAccess(const std::string &operation,
                                    void *entityPtr) {
    getInstance().trackEntityAccessInternal(operation, entityPtr);
}

void DebugSystem::trackEntityAccessInternal(const std::string &operation,
                                            void *entityPtr) {
    std::lock_guard<std::mutex> lock(entityMutex_);
    auto it = activeEntities_.find(entityPtr);
    if (it != activeEntities_.end()) {
        debug("Entity",
              operation + " on " + it->second + " at " +
                  std::to_string(reinterpret_cast<uintptr_t>(entityPtr)));
    } else {
        error("Entity",
              "Access to unknown entity at " +
                  std::to_string(reinterpret_cast<uintptr_t>(entityPtr)));
    }
}

void DebugSystem::trackNetworkMessage(const std::string &direction,
                                      const std::string &messageType,
                                      size_t size) {
    debug("Network", direction + " " + messageType + " (" +
                         std::to_string(size) + " bytes)");
}

void DebugSystem::trackNetworkError(const std::string &operation,
                                    const std::string &errorMsg) {
    error("Network", operation + " failed: " + errorMsg);
}

void DebugSystem::trackThreadStart(const std::string &threadName) {
    info("Thread", "Started thread: " + threadName);
}

void DebugSystem::trackThreadEnd(const std::string &threadName) {
    info("Thread", "Ended thread: " + threadName);
}

void DebugSystem::trackMutexLock(const std::string &mutexName) {
    debug("Mutex", "Locking: " + mutexName);
}

void DebugSystem::trackMutexUnlock(const std::string &mutexName) {
    debug("Mutex", "Unlocking: " + mutexName);
}

void DebugSystem::startTimer(const std::string &timerName) {
    getInstance().startTimerInternal(timerName);
}

void DebugSystem::startTimerInternal(const std::string &timerName) {
    std::lock_guard<std::mutex> lock(timerMutex_);
    activeTimers_[timerName] = std::chrono::high_resolution_clock::now();
}

void DebugSystem::endTimer(const std::string &timerName) {
    getInstance().endTimerInternal(timerName);
}

void DebugSystem::endTimerInternal(const std::string &timerName) {
    std::lock_guard<std::mutex> lock(timerMutex_);
    auto it = activeTimers_.find(timerName);
    if (it != activeTimers_.end()) {
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
                            end - it->second)
                            .count();
        timerResults_[timerName].push_back(duration /
                                           1000.0); // Convert to milliseconds
        activeTimers_.erase(it);

        debug("Performance",
              timerName + " took " + std::to_string(duration / 1000.0) + "ms");
    }
}

void DebugSystem::printPerformanceStats() {
    //getInstance().printPerformanceStatsInternal();
}

//void DebugSystem::printPerformanceStatsInternal() {
//     std::lock_guard<std::mutex> lock(timerMutex_);
//
//     info("Performance", "=== PERFORMANCE STATISTICS ===");
//     for (const auto &pair : timerResults_) {
//         const std::string &timerName = pair.first;
//         const std::vector<double> &times = pair.second;
//
//         if (!times.empty()) {
//             double total = 0.0;
//             double min = times[0];
//             double max = times[0];
//
//             for (double time : times) {
//                 total += time;
//                 min = std::min(min, time);
//                 max = std::max(max, time);
//             }
//
//             double avg = total / times.size();
//             info("Performance",
//                  timerName + ": avg=" + std::to_string(avg) + "ms, min=" +
//                      std::to_string(min) + "ms, max=" + std::to_string(max) +
//                      "ms, count=" + std::to_string(times.size()));
//         }
//     }
// }

void DebugSystem::setupCrashHandler() {
    signal(SIGSEGV, handleCrash);
    signal(SIGABRT, handleCrash);
    signal(SIGFPE, handleCrash);
    signal(SIGILL, handleCrash);
    signal(SIGTERM, handleCrash);
}

void DebugSystem::handleCrash(int signal) {
    //critical("Crash", "CRASH DETECTED - Signal: " + std::to_string(signal));

#ifdef __linux__
    // Print stack trace (Linux only)
    void *array[10];
    size_t size = backtrace(array, 10);
    //char **strings = backtrace_symbols(array, size);

    //critical("Crash", "Stack trace:");
    //for (size_t i = 0; i < size; i++) {
    //    critical("Crash", "  " + std::string(strings[i]));
    //}

    //free(strings);
#else
    // Windows/other platforms - no stack trace available
    critical("Crash", "Stack trace not available on this platform");
#endif

    // Print final stats
    //getInstance().printMemoryStatsInternal();
    //getInstance().printPerformanceStatsInternal();

    // Force exit
#ifdef __linux__
    _exit(1);
#else
    std::exit(1);
#endif
}
