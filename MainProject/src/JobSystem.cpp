// this file was created with major AI Assistance

#include "JobSystem.h"
#include <iostream>

void JobSystem::initialize(int threads) {
    threads = std::max(1, threads);
    for (int i = 0; i < threads; ++i)
    {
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
                try { job(); }
                catch (...) {
                    std::cerr << "Exception in job" << std::endl;
                }
                if (in_flight_.fetch_sub(1, std::memory_order_acq_rel) == 1) {
                    // last job of the batch finished
                    cv_.notify_all();
                }
            }
        });
    }
}

void JobSystem::runJobs(const std::vector<Job>& batch) {
    {
        std::lock_guard<std::mutex> lk(m_);
        for (auto& j : batch)
            q_.push_back(j);

        in_flight_.fetch_add(batch.size(), std::memory_order_release);
    }

    cv_.notify_all();

    {
        std::unique_lock<std::mutex> lk(m_);
        cv_.wait(lk, [&] {
            return in_flight_.load(std::memory_order_acquire) == 0;
        });
    }
}

void JobSystem::cleanup() {
    {
        std::lock_guard<std::mutex> lk(m_);
        stopping_ = true;
    }

    cv_.notify_all();

    for (auto& t : workers_) {
        if (t.joinable())
            t.join();
    }
}

JobSystem::~JobSystem()
{
    cleanup();
};
