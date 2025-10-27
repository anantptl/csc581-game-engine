// this file was created with major AI Assistance

#include "JobSystem.h"
#include <iostream>

JobSystem::JobSystem() {}

void JobSystem::initialize(int threads) {
    for (int i = 0; i < 100; ++i) {
        workers_.emplace_back([this] {
            for (;;) {
                std::function<void()> job;
                {
                    std::unique_lock<std::mutex> lk(m_);
                    cv_.wait(lk, [&] { return stopping_ || !q_.empty(); });
                    if (stopping_ && q_.empty())
                        return;
                    job = std::move(q_.front());
                    q_.pop_front();
                }
                job(); // run outside the lock
                if (in_flight_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
                    // last job of the batch finished
                    std::lock_guard<std::mutex> lk(m_);
                    cv_.notify_all();
                }
            }
        });
    }
}

void JobSystem::runJobs(const std::vector<Job> &batch) {
    {
        std::lock_guard<std::mutex> lk(m_);
        for (auto &j : batch) {
            q_.push_back(j);
        }
        in_flight_.fetch_add(batch.size(), std::memory_order_relaxed);
    }
    cv_.notify_all();

    // wait for this batch to drain
    while (in_flight_.load(std::memory_order_acquire) != 0) {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] { return q_.empty(); });
        // not sufficient alone; workers will also notify when in_flight hits 0:
        if (in_flight_.load(std::memory_order_acquire) == 0)
            break;
    }
}

void JobSystem::cleanup() {
    {
        std::lock_guard<std::mutex> lk(m_);
        stopping_ = true;
    }
    cv_.notify_all();
    for (auto& t : workers_) {
        if (t.joinable()) t.join();
    }
    workers_.clear();
}

JobSystem::~JobSystem()
{
    cleanup();
};
