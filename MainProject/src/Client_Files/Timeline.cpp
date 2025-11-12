// this file has extensive AI assistance

#include "Timeline.h"
#include <chrono>

Timeline::Timeline()
    : lastCounter_(SDL_GetPerformanceCounter()),
      frequency_(SDL_GetPerformanceFrequency()), elapsedSeconds_(0.0),
      scale_(1.0f), paused_(false), deltaTime_(0.0f), running_(true),
      timelineThread_(&Timeline::timelineThreadLoop, this) {}

Timeline::~Timeline() {
    running_ = false;
    if (timelineThread_.joinable()) {
        timelineThread_.join();
    }
}

void Timeline::reset() {
    std::lock_guard<std::mutex> resetLock(resetMutex_);
    lastCounter_.store(SDL_GetPerformanceCounter(), std::memory_order_release);
    elapsedSeconds_.store(0.0, std::memory_order_release);
}

float Timeline::getDeltaTime() const {
    return deltaTime_.load(std::memory_order_acquire);
}

void Timeline::pause() {
    paused_.store(true, std::memory_order_release);
}

void Timeline::unpause() {
    paused_.store(false, std::memory_order_release);
    // Update counter when unpausing to avoid large dt spike
    std::lock_guard<std::mutex> resetLock(resetMutex_);
    lastCounter_.store(SDL_GetPerformanceCounter(), std::memory_order_release);
}

void Timeline::togglePause() {
    bool wasPaused = paused_.load(std::memory_order_acquire);
    paused_.store(!wasPaused, std::memory_order_release);
    if (wasPaused) {
        // Was paused, now unpaused - update counter to avoid large dt spike
        std::lock_guard<std::mutex> resetLock(resetMutex_);
        lastCounter_.store(SDL_GetPerformanceCounter(), std::memory_order_release);
    }
}

void Timeline::setScale(float scale) {
    float clamped = (scale < kMinScale) ? kMinScale : (scale > kMaxScale) ? kMaxScale : scale;
    scale_.store(clamped, std::memory_order_release);
}

void Timeline::multiplyScale(float factor) {
    if (factor <= 0.0f) {
        return;
    }
    float current = scale_.load(std::memory_order_acquire);
    float newScale = current * factor;
    float clamped = (newScale < kMinScale) ? kMinScale : (newScale > kMaxScale) ? kMaxScale : newScale;
    scale_.store(clamped, std::memory_order_release);
}

float Timeline::getScale() const {
    return scale_.load(std::memory_order_acquire);
}

bool Timeline::isPaused() const {
    return paused_.load(std::memory_order_acquire);
}

double Timeline::getElapsedSeconds() const {
    return elapsedSeconds_.load(std::memory_order_acquire);
}

float Timeline::tick() {
    Uint64 now = SDL_GetPerformanceCounter();
    
    // Lock-free reads of state
    bool isPaused = paused_.load(std::memory_order_acquire);
    float currentScale = scale_.load(std::memory_order_acquire);
    
    // Calculate delta time (atomic read, then update)
    Uint64 last = lastCounter_.exchange(now, std::memory_order_acq_rel);
    double dt = static_cast<double>(now - last) / static_cast<double>(frequency_);

    if (isPaused) {
        deltaTime_.store(0.0f, std::memory_order_release);
        return 0.0f;
    }

    float scaled = static_cast<float>(dt) * currentScale;
    
    // Update elapsed time atomically (lock-free)
    double currentElapsed = elapsedSeconds_.load(std::memory_order_acquire);
    elapsedSeconds_.store(currentElapsed + static_cast<double>(scaled), std::memory_order_release);
    
    // Store result atomically for lock-free reads
    deltaTime_.store(scaled, std::memory_order_release);
    return scaled;
}

void Timeline::timelineThreadLoop() {
    while (running_.load(std::memory_order_acquire)) {
        tick();
        // Sleep to control update frequency (200Hz = 5000 microseconds)
        // This matches typical frame rates and reduces lock contention
        std::this_thread::sleep_for(
            std::chrono::microseconds(kTimelineUpdateIntervalUs));
    }
}
