
#ifndef REQUEST_RESPONSE_HPP
#define REQUEST_RESPONSE_HPP

#include <string>

using namespace std;

struct Request {
    int client_fd;
    string payload;
};

struct Response {
    int client_fd;
    string payload;
};

#endif
