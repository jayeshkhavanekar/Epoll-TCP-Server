
#ifndef EPOLL_HPP
#define EPOLL_HPP

#include <sys/epoll.h>
#include <cstdint>

class Epoll {

private:
    int epoll_fd;

public:
    // Constructor and destructor
    Epoll();
    ~Epoll();

    // Create epoll instance
    bool create();

    // Register file descriptor
    bool add(int fd, uint32_t events);

    // Modify registered events
    bool modify(int fd, uint32_t events);

    // Remove file descriptor
    bool remove(int fd);

    // Wait for events
    int wait(
        struct epoll_event* events,
        int max_events,
        int timeout
    );
};

#endif
