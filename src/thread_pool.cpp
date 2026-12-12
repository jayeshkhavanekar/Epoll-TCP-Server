
#include "thread_pool.hpp"

#include <sys/eventfd.h>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <utility>

using namespace std;


// Constructor
ThreadPool::ThreadPool(
    TaskQueue& task_queue,
    ResponseQueue& response_queue
)
    : task_queue(task_queue),
      response_queue(response_queue),
      stopped(false),
      event_fd(-1) {
}


// Destructor
ThreadPool::~ThreadPool() {
    stop();
}


// Initialize ThreadPool
bool ThreadPool::start() {

    if (event_fd != -1 || !workers.empty() || stopped) {
        return false;
    }

    // Create eventfd for worker notifications
    event_fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);

    if (event_fd == -1) {
        return false;
    }

    // Create exactly four worker threads
    try {

        for (int i = 0; i < 4; i++) {
            workers.emplace_back(&ThreadPool::worker, this);
        }

    }
    catch (...) {

        stopped = true;

        task_queue.stop();

        for (auto& thread : workers) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        workers.clear();

        close(event_fd);
        event_fd = -1;

        return false;
    }

    return true;
}


// Worker execution function
void ThreadPool::worker() {

    while (true) {

        Request request;

        // Retrieve request from TaskQueue
        if (!task_queue.pop(request)) {
            break;
        }

        // Process request
        Response response = processRequest(request);

        // Push completed response
        response_queue.push(move(response));

        // Notify main event loop through eventfd
        uint64_t notification = 1;

        while (write(event_fd, &notification,
                     sizeof(notification)) == -1) {

            if (errno == EINTR) {
                continue;
            }

            break;
        }
    }
}


// Process incoming request
Response ThreadPool::processRequest(const Request& request) {

    Response response;

    response.client_fd = request.client_fd;

    // Initial request processing: echo response
    response.payload = request.payload;

    return response;
}


// Graceful shutdown
void ThreadPool::stop() {

    if (stopped.exchange(true)) {
        return;
    }

    // Wake all workers waiting inside TaskQueue
    task_queue.stop();

    // Wait for all workers to finish
    for (auto& thread : workers) {

        if (thread.joinable()) {
            thread.join();
        }
    }

    workers.clear();

    // Close eventfd
    if (event_fd != -1) {
        close(event_fd);
        event_fd = -1;
    }
}


// Return eventfd
int ThreadPool::getEventFd() const {
    return event_fd;
}
