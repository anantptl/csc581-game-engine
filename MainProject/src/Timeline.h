#pragma once
#include <SDL3/SDL.h>

/**
 * @class Timeline
 * @brief Represents a scalable, pausable timeline that can be anchored to real
 * time.
 *
 * The Timeline tracks elapsed time with adjustable scale and pause state.
 * It can be ticked each frame to compute delta time, and provides methods
 * to pause/unpause and change time scale without changing game objects.
 */
class Timeline {
  public:
    Timeline();
    ~Timeline() = default;

    /** @brief Reset the timeline to now with zeroed elapsed time. */
    void reset();

    /**
     * @brief Update internal state based on real time and return scaled dt
     * (seconds).
     * @return Delta time in seconds, after applying scale and pause.
     */
    float tick();

    /** @brief Pause the timeline (dt becomes 0 while paused). */
    void pause();

    /** @brief Unpause the timeline (time resumes from current moment). */
    void unpause();

    /** @brief Toggle pause state. */
    void togglePause();

    /** @brief Set the time scale factor (e.g., 0.5 = half-speed, 2.0 = double).
     */
    void setScale(float scale);

    /** @brief Multiply the time scale by a factor with clamping to safe range.
     */
    void multiplyScale(float factor);

    /** @brief Get current time scale. */
    float getScale() const { return scale_; }

    /** @brief Is timeline paused? */
    bool isPaused() const { return paused_; }

    /** @brief Get total elapsed time in seconds (scaled). */
    double getElapsedSeconds() const { return elapsedSeconds_; }

  private:
    Uint64 lastCounter_;
    Uint64 frequency_;
    double elapsedSeconds_;
    float scale_;
    bool paused_;

    /** @brief Minimum and maximum allowed time scale (matches clock demo). */
    static constexpr float kMinScale = 0.5f;
    static constexpr float kMaxScale = 8.0f;
};
