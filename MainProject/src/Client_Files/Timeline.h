// this file has extensive AI assistance

#pragma once
#include <SDL3/SDL.h>
#include <atomic>
#include <mutex>
#include <thread>

/**
 * @class Timeline
 * @brief Scalable, pausable timeline anchored to real time.
 *
 * The Timeline tracks elapsed time with an adjustable scale and pause state.
 * Timeline processing runs in a dedicated background thread, providing
 * lock-free delta time reads for the main thread. Use pause(), unpause(),
 * togglePause(), and setScale() to control time progression without
 * changing simulation state elsewhere.
 *
 * Typical usage:
 * - Construct a Timeline (background thread starts automatically).
 * - Once per frame, call getDeltaTime() to obtain a scaled delta time in
 * seconds.
 * - Adjust playback speed with setScale() or multiplyScale().
 * - Pause and resume with pause(), unpause(), or togglePause().
 *
 * @note getDeltaTime() returns 0 while paused.
 * @note Timeline processing runs in a separate thread for optimal performance.
 */
class Timeline {
  public:
    /**
     * @brief Construct a new Timeline.
     *
     * Initializes internal high-resolution counters and starts in an
     * unpaused state with a scale of 1.0. Automatically starts the
     * background timeline processing thread.
     */
    Timeline();

    /**
     * @brief Destroy the Timeline.
     *
     * Stops the background thread and waits for it to complete.
     */
    ~Timeline();

    /**
     * @brief Reset the timeline to the current moment.
     *
     * Sets the reference counter to now and zeroes the accumulated scaled
     * elapsed time. Thread-safe.
     */
    void reset();

    /**
     * @brief Get the current delta time from the timeline.
     *
     * Returns the latest computed delta time in seconds. This is a lock-free
     * read operation suitable for the main thread. The value is continuously
     * updated by the background timeline processing thread.
     *
     * @return float Delta time in seconds after applying scale and pause.
     */
    float getDeltaTime() const;

    /**
     * @brief Pause the timeline.
     *
     * While paused, getDeltaTime() returns 0 and elapsed time does not advance.
     * Thread-safe.
     */
    void pause();

    /**
     * @brief Unpause the timeline.
     *
     * Time resumes from the current real time reference. Thread-safe.
     */
    void unpause();

    /**
     * @brief Toggle the pause state.
     * Thread-safe.
     */
    void togglePause();

    /**
     * @brief Set the time scale factor.
     *
     * Values below 1 slow time; values above 1 speed it up.
     * The value is clamped to [kMinScale, kMaxScale]. Thread-safe.
     *
     * @param scale Desired time scale (e.g., 0.5 = half-speed, 2.0 = double).
     */
    void setScale(float scale);

    /**
     * @brief Multiply the current time scale by a factor.
     *
     * The resulting value is clamped to [kMinScale, kMaxScale]. Thread-safe.
     *
     * @param factor Multiplicative factor to apply to the current scale.
     */
    void multiplyScale(float factor);

    /**
     * @brief Get the current time scale.
     * @return float Current scale value. Thread-safe.
     */
    float getScale() const;

    /**
     * @brief Query whether the timeline is paused.
     * @return bool True if paused; false otherwise. Thread-safe.
     */
    bool isPaused() const;

    /**
     * @brief Get the total accumulated elapsed time in seconds (scaled).
     * @return double Total scaled elapsed time in seconds. Thread-safe.
     */
    double getElapsedSeconds() const;

  private:
    /**
     * @brief Internal tick method called by the background thread.
     *
     * Computes the real-time delta since the previous tick, applies the
     * current scale, and updates the atomic delta time value.
     *
     * @return float Delta time in seconds after applying scale and pause.
     */
    float tick();

    /**
     * @brief Background thread function that continuously processes timeline.
     *
     * Runs at high frequency to provide accurate delta time measurements.
     * Exits when running_ becomes false.
     */
    void timelineThreadLoop();

    /** @brief Last high-resolution counter value captured by tick/reset. */
    std::atomic<Uint64> lastCounter_;
    /** @brief High-resolution counter frequency (ticks per second). */
    Uint64 frequency_;
    /** @brief Accumulated elapsed time in seconds after scaling. */
    std::atomic<double> elapsedSeconds_;
    /** @brief Current time scale factor (atomic for lock-free access). */
    std::atomic<float> scale_;
    /** @brief Whether the timeline is currently paused (atomic for lock-free
     * access). */
    std::atomic<bool> paused_;

    /** @brief Atomic delta time value updated by background thread, read by
     * main thread. */
    std::atomic<float> deltaTime_;
    /** @brief Mutex protecting reset operations (rare, so minimal contention).
     */
    mutable std::mutex resetMutex_;

    /** @brief Background thread for timeline processing. */
    std::thread timelineThread_;
    /** @brief Atomic flag controlling background thread execution. */
    std::atomic<bool> running_;

    /** @brief Minimum and maximum allowed time scale. */
    static constexpr float kMinScale = 0.5f;
    static constexpr float kMaxScale = 8.0f;
    /** @brief Timeline thread update frequency in microseconds (5000 = 200Hz).
     */
    static constexpr int kTimelineUpdateIntervalUs = 5000;
};
