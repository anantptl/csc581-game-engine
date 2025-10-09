// this file has extensive AI assistance

#include "Timeline.h"

Timeline::Timeline()
    : lastCounter_(SDL_GetPerformanceCounter()),
      frequency_(SDL_GetPerformanceFrequency()), elapsedSeconds_(0.0),
      scale_(1.0f), paused_(false) {}

void Timeline::reset() {
    lastCounter_ = SDL_GetPerformanceCounter();
    elapsedSeconds_ = 0.0;
}

float Timeline::tick() {
    Uint64 now = SDL_GetPerformanceCounter();
    double dt = static_cast<double>(now - lastCounter_) /
                static_cast<double>(frequency_);
    lastCounter_ = now;

    if (paused_) {
        return 0.0f;
    }

    float scaled = static_cast<float>(dt) * scale_;
    elapsedSeconds_ += static_cast<double>(scaled);
    return scaled;
}

void Timeline::pause() { paused_ = true; }

void Timeline::unpause() {
    paused_ = false;
    lastCounter_ = SDL_GetPerformanceCounter();
}

void Timeline::togglePause() {
    paused_ = !paused_;
    if (!paused_)
        lastCounter_ = SDL_GetPerformanceCounter();
}

void Timeline::setScale(float scale) {
    if (scale < kMinScale) {
        scale_ = kMinScale;
    } else if (scale > kMaxScale) {
        scale_ = kMaxScale;
    } else {
        scale_ = scale;
    }
}

void Timeline::multiplyScale(float factor) {
    if (factor <= 0.0f) {
        return;
    }
    setScale(scale_ * factor);
}
