#include "response_queue.hpp"

using namespace std;


// Constructor
ResponseQueue::ResponseQueue() {
}


// Push response into queue
void ResponseQueue::push(Response response) {

    lock_guard<mutex> lock(queue_mutex);

    responses.push(move(response));
}


// Retrieve response from queue
bool ResponseQueue::pop(Response& response) {

    lock_guard<mutex> lock(queue_mutex);

    if (responses.empty()) {
        return false;
    }

    response = move(responses.front());

    responses.pop();

    return true;
}
