#pragma once
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

using Job = std::function<void()>;

class JobSystem {
  public:
    static JobSystem &getInstance() {
        static JobSystem instance;
        return instance;
    }

    JobSystem(const JobSystem &) = delete;

    JobSystem &operator=(const JobSystem &) = delete;

    // Run a batch of jobs and wait for completion
    void runJobs(const std::vector<Job> &jobs);

    void initialize(int threadCount);

    void cleanup();

  private:
    JobSystem();

    ~JobSystem();

    std::mutex m_;
    std::condition_variable cv_;
    std::deque<std::function<void()>> q_;
    std::atomic<size_t> in_flight_{0};
    bool stopping_ = false;
    std::vector<std::thread> workers_;
};
