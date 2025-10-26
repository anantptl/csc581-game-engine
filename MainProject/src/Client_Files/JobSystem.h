// this file was created with major AI Assistance

#pragma once
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

/**
 * @brief A unit of work to be executed by the job system.
 *
 * A Job is any callable with the signature `void()`.
 */
using Job = std::function<void()>;

/**
 * @brief Minimal thread-pool based job system singleton.
 *
 * Provides a simple API to initialize a worker pool, dispatch a batch of jobs,
 * wait for their completion, and clean up resources. This class is a
 * thread-safe singleton; use getInstance() to access the global instance.
 */
class JobSystem {
  public:
    /**
     * @brief Get the global JobSystem instance.
     * @return Reference to the singleton instance.
     */
    static JobSystem& getInstance() {
        static JobSystem instance;
        static std::once_flag flag;
        std::call_once(flag, [&]{ instance.initialize(std::thread::hardware_concurrency()); });
        return instance;
    }


    /**
     * @brief Deleted copy constructor to enforce singleton semantics.
     */
    JobSystem(const JobSystem &) = delete;

    /**
     * @brief Deleted copy assignment to enforce singleton semantics.
     * @return Reference to this (unreachable, declaration only).
     */
    JobSystem &operator=(const JobSystem &) = delete;

    /**
     * @brief Run a batch of jobs and block until all have completed.
     * @param jobs Collection of jobs to enqueue for execution.
     *
     * Jobs may execute in parallel across the internal worker threads. This
     * call returns only after all jobs in the batch have finished.
     */
    void runJobs(const std::vector<Job> &jobs);

    /**
     * @brief Initialize the worker thread pool.
     * @param threadCount Number of worker threads to create (>= 1).
     *
     * Safe to call once before dispatching jobs. Calling initialize() more
     * than once without a corresponding cleanup() is undefined behavior.
     */
    void initialize(int threadCount);

    /**
     * @brief Stop all workers and release resources.
     *
     * Drains the queue, signals workers to stop, and joins all threads.
     * Safe to call during shutdown. Do not submit jobs after cleanup().
     */
    void cleanup();

  private:
    /**
     * @brief Construct a JobSystem. Private to enforce singleton.
     */
    JobSystem();

    /**
     * @brief Destroy the JobSystem, ensuring cleanup of worker resources.
     */
    ~JobSystem();

    /** Mutex guarding access to the queue and coordination state. */
    std::mutex m_;
    /** Condition variable used to wake worker threads. */
    std::condition_variable cv_;
    /** FIFO queue of pending jobs. */
    std::deque<std::function<void()>> q_;
    /** Number of jobs currently in flight (enqueued or executing). */
    std::atomic<size_t> in_flight_{0};
    /** Flag indicating the system is stopping and workers should exit. */
    bool stopping_ = false;
    /** Worker thread pool. */
    std::vector<std::thread> workers_;
};
