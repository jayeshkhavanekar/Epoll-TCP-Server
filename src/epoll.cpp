
#include "epoll.hpp"

#include <unistd.h>
#include <cerrno>

using namespace std;

//Constructor
Epoll::Epoll() {
    epoll_fd = -1;
}

//Destructor
Epoll::~Epoll() {
    if (epoll_fd != -1) {
        close(epoll_fd);
    }
}

//Create epoll instance
bool Epoll::create() {
    epoll_fd = epoll_create1(0);
    if (epoll_fd == -1) {
        return false;
    }
    return true;
}


//Add file descriptor
bool Epoll::add(int fd, uint32_t events) {
    epoll_event event{};
    event.events = events;
    event.data.fd = fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event) == -1) {
        return false;
    }
    return true;
}


//Modify registered events
bool Epoll::modify(int fd, uint32_t events) {
    epoll_event event{};
    event.events = events;
    event.data.fd = fd;

    if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event) == -1) {
        return false;
    }
    return true;
}


//Remove file descriptor
bool Epoll::remove(int fd) {

    if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr) == -1) {
        return false;
    }
    return true;
}


//Wait for events
int Epoll::wait(struct epoll_event* events, int max_events, int timeout) {

    return epoll_wait(epoll_fd, events, max_events, timeout);
}
