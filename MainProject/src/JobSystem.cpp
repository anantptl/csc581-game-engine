#include "JobSystem.h"
#include <iostream>

JobSystem::JobSystem() {}

void JobSystem::initialize(int threadCount) {
    numThreads = threadCount;
    for (int i = 0; i < threadCount; i++) {
        // spawn worker threads once, keep them alive
        workers.emplace_back([this, i]() { workerLoop(i); });
    }
}

JobSystem::~JobSystem() {
    {
        std::unique_lock<std::mutex> lock(mtx);
        shuttingDown = true;
        cvJobs.notify_all();
    }
    for (auto& t : workers) {
        if (t.joinable()) t.join();
    }
}

void JobSystem::runJobs(const std::vector<Job>& jobs) {
    if (jobs.empty()) return;
    {
        std::unique_lock<std::mutex> lock(mtx);
        currentJobsBuffer = jobs;          // copy into owned storage
        currentJobs = &currentJobsBuffer;  // safe pointer
        nextJobIndex = 0;
        jobsRemaining = (int)currentJobsBuffer.size();
        hasJobs = true;
    }

    cvJobs.notify_all(); // wake all workers

    // Wait for all jobs to complete
    std::unique_lock<std::mutex> lock(mtx);
    cvDone.wait(lock, [&]() { return jobsRemaining == 0; });
    hasJobs = false;
}

void JobSystem::workerLoop(int threadId) {
    while (true) {
        std::unique_lock<std::mutex> lock(mtx);
        cvJobs.wait(lock, [&]() { return hasJobs || shuttingDown; });

        if (shuttingDown) break;

        // take a local copy of the pointer
        auto jobs = currentJobs;
        lock.unlock();

        while (true) {
            size_t index = nextJobIndex.fetch_add(1);
            if (index >= jobs->size()) break;

            // Run the job
            (*jobs)[index]();

            if (jobsRemaining.fetch_sub(1) == 1) {
                std::lock_guard<std::mutex> lock2(mtx);
                cvDone.notify_one();
            }
        }
    }
}
