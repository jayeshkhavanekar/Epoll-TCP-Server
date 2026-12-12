#ifndef THREAD_POOL_HPP
#define THREAD_POOL_HPP

#include <thread>
#include <vector>
#include <atomic>

#include "task_queue.hpp"
#include "response_queue.hpp"

using namespace std;

class ThreadPool {

private:

    TaskQueue& task_queue;

    ResponseQueue& response_queue;

    vector<thread> workers;

    atomic<bool> stopped;

    int event_fd;

    // Worker execution function
    void worker();

    // Request processing function
    Response processRequest(const Request& request);

public:

    ThreadPool(
        TaskQueue& task_queue,
        ResponseQueue& response_queue
    );

    ~ThreadPool();

    // Initialize four workers and eventfd
    bool start();

    // Graceful shutdown
    void stop();

    // Return eventfd to server.cpp
    int getEventFd() const;
};

#endif
