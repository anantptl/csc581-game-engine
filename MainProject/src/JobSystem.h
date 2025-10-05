#pragma once
#include <functional>
#include <vector>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <mutex>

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
    void runJobs(const std::vector<Job>& jobs);

    void initialize(int threadCount);

private:

    JobSystem();

    ~JobSystem();

    void workerLoop(int threadId);

    int numThreads;
    std::vector<std::thread> workers;

    // Shared job data
    std::vector<Job> currentJobsBuffer;
    const std::vector<Job>* currentJobs{nullptr};

    std::atomic<size_t> nextJobIndex{0};
    std::atomic<int> jobsRemaining{0};

    std::exception_ptr batchException = nullptr;
    bool initialized = false;

    // Sync
    std::mutex mtx;
    std::condition_variable cvJobs;
    std::condition_variable cvDone;
    bool shuttingDown{false};
    std::atomic<bool> hasJobs{false};
};
