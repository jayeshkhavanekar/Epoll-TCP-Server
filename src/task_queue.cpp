
#include "task_queue.hpp"

using namespace std;


// Constructor
TaskQueue::TaskQueue() {
    stopped = false;
}


// Push request into queue
void TaskQueue::push(Request request) {

    {
        lock_guard<mutex> lock(queue_mutex);

        if (stopped) {
            return;
        }

        tasks.push(move(request));
    }

    condition.notify_one();
}


// Retrieve request from queue
bool TaskQueue::pop(Request& request) {

    unique_lock<mutex> lock(queue_mutex);

    condition.wait(lock, [this]() {
        return !tasks.empty() || stopped;
    });

    if (tasks.empty()) {
        return false;
    }

    request = move(tasks.front());

    tasks.pop();

    return true;
}


// Stop queue
void TaskQueue::stop() {

    {
        lock_guard<mutex> lock(queue_mutex);

        stopped = true;
    }

    condition.notify_all();
}
