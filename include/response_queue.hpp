
#ifndef RESPONSE_QUEUE_HPP
#define RESPONSE_QUEUE_HPP

#include <queue>
#include <mutex>

#include "request_response.hpp"

using namespace std;

class ResponseQueue {

private:

    queue<Response> responses;

    mutex queue_mutex;

public:

    ResponseQueue();

    void push(Response response);

    bool pop(Response& response);
};

#endif
