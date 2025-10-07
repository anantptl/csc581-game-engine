// this file has extensive AI assistance

#pragma once
#include <SDL3/SDL.h>

/**
 * @class Timeline
 * @brief Scalable, pausable timeline anchored to real time.
 *
 * The Timeline tracks elapsed time with an adjustable scale and pause state.
 * Call tick() each frame to compute a frame delta in seconds. Use pause(),
 * unpause(), togglePause(), and setScale() to control time progression without
 * changing simulation state elsewhere.
 *
 * Typical usage:
 * - Construct a Timeline and call reset() once at startup.
 * - Once per frame, call tick() to obtain a scaled delta time in seconds.
 * - Adjust playback speed with setScale() or multiplyScale().
 * - Pause and resume with pause(), unpause(), or togglePause().
 *
 * @note tick() returns 0 while paused.
 */
class Timeline {
  public:
    /**
     * @brief Construct a new Timeline.
     *
     * Initializes internal high-resolution counters and starts in an
     * unpaused state with a scale of 1.0.
     */
    Timeline();

    /**
     * @brief Destroy the Timeline.
     */
    ~Timeline() = default;

    /**
     * @brief Reset the timeline to the current moment.
     *
     * Sets the reference counter to now and zeroes the accumulated scaled
     * elapsed time.
     */
    void reset();

    /**
     * @brief Advance the timeline based on real time and return scaled delta.
     *
     * Computes the real-time delta since the previous tick, applies the
     * current scale, and returns the result in seconds. While paused, the
     * returned value is 0 and accumulated elapsed time does not increase.
     *
     * @return float Delta time in seconds after applying scale and pause.
     */
    float tick();

    /**
     * @brief Pause the timeline.
     *
     * While paused, tick() returns 0 and elapsedSeconds_ does not advance.
     */
    void pause();

    /**
     * @brief Unpause the timeline.
     *
     * Time resumes from the current real time reference.
     */
    void unpause();

    /**
     * @brief Toggle the pause state.
     */
    void togglePause();

    /**
     * @brief Set the time scale factor.
     *
     * Values below 1 slow time; values above 1 speed it up.
     * The value is clamped to [kMinScale, kMaxScale].
     *
     * @param scale Desired time scale (e.g., 0.5 = half-speed, 2.0 = double).
     */
    void setScale(float scale);

    /**
     * @brief Multiply the current time scale by a factor.
     *
     * The resulting value is clamped to [kMinScale, kMaxScale].
     *
     * @param factor Multiplicative factor to apply to the current scale.
     */
    void multiplyScale(float factor);

    /**
     * @brief Get the current time scale.
     * @return float Current scale value.
     */
    float getScale() const { return scale_; }

    /**
     * @brief Query whether the timeline is paused.
     * @return bool True if paused; false otherwise.
     */
    bool isPaused() const { return paused_; }

    /**
     * @brief Get the total accumulated elapsed time in seconds (scaled).
     * @return double Total scaled elapsed time in seconds.
     */
    double getElapsedSeconds() const { return elapsedSeconds_; }

  private:
    /** @brief Last high-resolution counter value captured by tick/reset. */
    Uint64 lastCounter_;
    /** @brief High-resolution counter frequency (ticks per second). */
    Uint64 frequency_;
    /** @brief Accumulated elapsed time in seconds after scaling. */
    double elapsedSeconds_;
    /** @brief Current time scale factor. */
    float scale_;
    /** @brief Whether the timeline is currently paused. */
    bool paused_;

    /** @brief Minimum and maximum allowed time scale. */
    static constexpr float kMinScale = 0.5f;
    static constexpr float kMaxScale = 8.0f;
};
