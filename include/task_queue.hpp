
#ifndef TASK_QUEUE_HPP
#define TASK_QUEUE_HPP

#include <queue>
#include <mutex>
#include <condition_variable>

#include "request_response.hpp"

using namespace std;

class TaskQueue {

private:

    queue<Request> tasks;

    mutex queue_mutex;

    condition_variable condition;

    bool stopped;

public:

    TaskQueue();

    void push(Request request);

    bool pop(Request& request);

    void stop();
};

#endif
