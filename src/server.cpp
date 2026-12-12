#include <iostream>
#include <string>
#include <cstring>
#include <cstdint>
#include <csignal>
#include <cerrno>
#include <unordered_map>
#include <unordered_set>

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "request_response.hpp"
#include "epoll.hpp"
#include "connection.hpp"
#include "task_queue.hpp"
#include "response_queue.hpp"
#include "thread_pool.hpp"

using namespace std;

const int PORT = 8080;
const uint32_t MAX_PAYLOAD = 4096;
const int MAX_EVENTS = 64;

volatile sig_atomic_t running = 1;

Epoll epoll;
TaskQueue task_queue;
ResponseQueue response_queue;
ThreadPool thread_pool(task_queue, response_queue);

unordered_map<int, ClientConnection> clients;
unordered_set<int> in_flight;   // clients waiting for a worker response

int listen_fd = -1;
int event_fd = -1;


// Ctrl+C handler
void handleSigint(int) {
    running = 0;
}


// Close a client. If a worker still owns its request,
// only mark it closed; the fd is closed when the response arrives.
void closeClient(int fd) {

    auto it = clients.find(fd);
    if (it == clients.end()) {
        return;
    }

    cout << "[DISCONNECT] Client fd " << fd << " disconnected\n";

    epoll.remove(fd);

    if (in_flight.count(fd) > 0) {
        it->second.connected = false;
        return;
    }

    close(fd);
    clients.erase(it);
}


// Parse one complete request from input_buffer and hand it to the workers
void processInput(int fd) {

    ClientConnection& conn = clients.at(fd);

    // One request at a time per client
    if (in_flight.count(fd) > 0 || !conn.output_buffer.empty()) {
        return;
    }

    if (conn.input_buffer.size() < 4) {
        return;
    }

    uint32_t net_length;
    memcpy(&net_length, conn.input_buffer.data(), 4);
    uint32_t length = ntohl(net_length);

    if (length > MAX_PAYLOAD) {
        cout << "[ERROR] Client fd " << fd
             << " sent invalid length " << length << "\n";
        closeClient(fd);
        return;
    }

    if (conn.input_buffer.size() < 4 + length) {
        return;
    }

    Request request;
    request.client_fd = fd;
    request.payload = conn.input_buffer.substr(4, length);

    conn.input_buffer.erase(0, 4 + length);

    cout << "[REQUEST] fd " << fd << " (" << length << " bytes): "
         << request.payload << "\n";

    in_flight.insert(fd);
    task_queue.push(move(request));
}


// Send as much of output_buffer as the socket accepts
void flushOutput(int fd) {

    ClientConnection& conn = clients.at(fd);

    while (conn.response_sent < conn.output_buffer.size()) {

        ssize_t sent = send(
            fd,
            conn.output_buffer.data() + conn.response_sent,
            conn.output_buffer.size() - conn.response_sent,
            MSG_NOSIGNAL
        );

        if (sent > 0) {
            conn.response_sent += sent;
            continue;
        }

        if (sent == -1 && errno == EINTR) {
            continue;
        }

        if (sent == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            // Socket buffer full: wait for EPOLLOUT
            epoll.modify(fd, EPOLLIN | EPOLLOUT);
            return;
        }

        closeClient(fd);
        return;
    }

// Response fully sent
cout << "[RESPONSE] fd " << fd
     << ": " << conn.output_buffer.substr(4) << endl;

cout << "[SENT] fd " << fd
     << " (" << conn.output_buffer.size() - 4
     << " bytes)" << endl;

    conn.output_buffer.clear();
    conn.response_sent = 0;
    epoll.modify(fd, EPOLLIN);

    // Handle a request that arrived while we were busy
    processInput(fd);
}


void acceptClients() {

    while (true) {

        int fd = accept4(listen_fd, nullptr, nullptr, SOCK_NONBLOCK);

        if (fd == -1) {
            break;   // EAGAIN or error: nothing more to accept
        }

        if (!epoll.add(fd, EPOLLIN)) {
            close(fd);
            continue;
        }

        clients.emplace(fd, ClientConnection(fd));

        cout << "[CONNECT] Client fd " << fd << " connected\n";
    }
}


void readClient(int fd) {

    char buffer[4096];

    ssize_t received = recv(fd, buffer, sizeof(buffer), 0);

    if (received > 0) {

        ClientConnection& conn = clients.at(fd);
        conn.input_buffer.append(buffer, received);

        // Protect against clients that flood us while waiting
        if (conn.input_buffer.size() > 2 * (4 + MAX_PAYLOAD)) {
            cout << "[ERROR] Client fd " << fd << " sent too much data\n";
            closeClient(fd);
            return;
        }

        processInput(fd);
        return;
    }

    if (received == -1 &&
        (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
        return;
    }

    // received == 0 (client closed) or real error
    closeClient(fd);
}


// Collect finished responses from the worker threads
void handleResponses() {

    // Reset the eventfd counter
    uint64_t counter;
    read(event_fd, &counter, sizeof(counter));

    Response response;

    while (response_queue.pop(response)) {

        int fd = response.client_fd;

        cout << "[WORKER] Response ready for fd " << fd << "\n";

        in_flight.erase(fd);

        auto it = clients.find(fd);
        if (it == clients.end()) {
            continue;
        }

        // Client left while the worker was busy
        if (!it->second.connected) {
            close(fd);
            clients.erase(it);
            continue;
        }

        uint32_t net_length = htonl(response.payload.size());

        string& out = it->second.output_buffer;
        out.assign(reinterpret_cast<char*>(&net_length), 4);
        out += response.payload;
        it->second.response_sent = 0;

        flushOutput(fd);
    }
}


int main() {

    // Only Ctrl+C is handled
    struct sigaction sa{};
    sa.sa_handler = handleSigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);

    // Listening socket
    listen_fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (listen_fd == -1) {
        cerr << "Socket creation failed\n";
        return 1;
    }

    int yes = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (bind(listen_fd, (sockaddr*)&addr, sizeof(addr)) == -1) {
        cerr << "Bind failed: " << strerror(errno) << "\n";
        close(listen_fd);
        return 1;
    }

    if (listen(listen_fd, SOMAXCONN) == -1) {
        cerr << "Listen failed: " << strerror(errno) << "\n";
        close(listen_fd);
        return 1;
    }

    // Worker threads and eventfd
    if (!thread_pool.start()) {
        cerr << "Thread pool start failed\n";
        close(listen_fd);
        return 1;
    }
    event_fd = thread_pool.getEventFd();

    // Epoll
    if (!epoll.create() ||
        !epoll.add(listen_fd, EPOLLIN) ||
        !epoll.add(event_fd, EPOLLIN)) {

        cerr << "Epoll setup failed\n";
        thread_pool.stop();
        close(listen_fd);
        return 1;
    }

    cout << "Server listening on port " << PORT << "\n";

    epoll_event events[MAX_EVENTS];

    while (running) {

        int count = epoll.wait(events, MAX_EVENTS, -1);

        if (count == -1) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }

        for (int i = 0; i < count; i++) {

            int fd = events[i].data.fd;
            uint32_t ev = events[i].events;

            if (fd == listen_fd) {
                acceptClients();
                continue;
            }

            if (fd == event_fd) {
                handleResponses();
                continue;
            }

            // Client event (skip if already closed earlier in this batch)
            auto it = clients.find(fd);
            if (it == clients.end() || !it->second.connected) {
                continue;
            }

            if (ev & (EPOLLERR | EPOLLHUP)) {
                closeClient(fd);
                continue;
            }

            if (ev & EPOLLIN) {
                readClient(fd);
            }

            // readClient may have closed this client
            it = clients.find(fd);
            if (it == clients.end() || !it->second.connected) {
                continue;
            }

            if (ev & EPOLLOUT) {
                flushOutput(fd);
            }
        }
    }

    // Shutdown
    cout << "\nShutting down\n";

    thread_pool.stop();

    for (auto it = clients.begin(); it != clients.end(); ++it) {
        close(it->first);
    }
    clients.clear();

    close(listen_fd);

    return 0;
}