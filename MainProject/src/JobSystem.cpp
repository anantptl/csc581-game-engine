#include "JobSystem.h"
#include <iostream>

JobSystem::JobSystem() {}

void JobSystem::initialize(int threadCount) {
    if (initialized) return;                    // guard re-init
    if (threadCount <= 0) threadCount = 1;      // avoid deadlock
    numThreads = threadCount;
    workers.reserve(threadCount);
    for (int i = 0; i < threadCount; ++i) {
        workers.emplace_back([this, i] { workerLoop(i); });
    }
    initialized = true;
}

void JobSystem::runJobs(const std::vector<Job>& jobs) {
    if (!initialized) initialize(std::max(1u, std::thread::hardware_concurrency()));
    if (jobs.empty()) return;

    {
        std::unique_lock<std::mutex> lock(mtx);

        // Do NOT overwrite shuttingDown here – destructor controls that.
        // Do NOT force hasJobs=false here – we use it to guard re-entry.

        if (hasJobs) {
            throw std::runtime_error("JobSystem::runJobs called while another batch is active");
        }

        currentJobsBuffer = jobs;               // copy into owned storage
        currentJobs      = &currentJobsBuffer;  // safe pointer for workers
        nextJobIndex.store(0, std::memory_order_relaxed);
        jobsRemaining.store((int)currentJobsBuffer.size(), std::memory_order_relaxed);
        batchException = nullptr;
        hasJobs = true;                         // mark batch active (under lock)
    }

    cvJobs.notify_all(); // wake all workers

    // Wait for all jobs to complete
    std::unique_lock<std::mutex> lock(mtx);
    cvDone.wait(lock, [&] {
        return jobsRemaining.load(std::memory_order_acquire) == 0;
    });

    // Batch done: mark inactive and wake sleepers so they can re-arm on the next batch
    hasJobs = false;
    lock.unlock();
    cvJobs.notify_all(); // wake any workers still parked on cvJobs

    // optional hygiene – safe because workers keep a local snapshot pointer
    currentJobs = nullptr;

    if (batchException) std::rethrow_exception(batchException);
}

void JobSystem::workerLoop(int threadId) {
    while (true) {
        std::unique_lock<std::mutex> lock(mtx);
        cvJobs.wait(lock, [&] { return hasJobs || shuttingDown; });
        if (shuttingDown && !hasJobs)
            break;

        auto jobs = currentJobs; // snapshot pointer under lock
        lock.unlock();

        for (;;) {
            size_t index = nextJobIndex.fetch_add(1, std::memory_order_relaxed);
            if (index >= jobs->size()) break;

            try {
                (*jobs)[index]();
            } catch (...) {
                std::lock_guard<std::mutex> g(mtx);
                if (!batchException) batchException = std::current_exception();
            }

            if (jobsRemaining.fetch_sub(1, std::memory_order_acq_rel) == 1) {
                std::lock_guard<std::mutex> g(mtx);
                cvDone.notify_all();
            }
        }
    }
}

JobSystem::~JobSystem() {
    {
        std::unique_lock<std::mutex> lock(mtx);
        shuttingDown = true;
        cvJobs.notify_all();
    }
    for (auto &t : workers) if (t.joinable()) t.join();
}
