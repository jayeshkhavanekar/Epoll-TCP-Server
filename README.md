# Epoll TCP Server

A High-Performance, Event-Driven TCP Server Built Using C++17 And Linux Epoll, Featuring A Multithreaded Worker Pool For Concurrent Request Processing.

## Overview

This project implements a TCP server using Linux's `epoll` I/O event notification mechanism.

The server follows an event-driven architecture in which a single event loop manages multiple client connections, while a fixed-size worker pool handles request processing concurrently.

A Task Queue and Response Queue coordinate communication between the event loop and worker threads. An `eventfd` notification mechanism allows the event loop to detect completed responses without continuously checking the response queue.

## Features

- Event-driven networking using Linux epoll.
- Multiple simultaneous TCP connections.
- Non-blocking socket event handling.
- Fixed-size thread pool with 4 worker threads.
- Thread-safe Task Queue.
- Thread-safe Response Queue.
- eventfd-based worker-to-event-loop notification.
- Persistent TCP connections supporting multiple requests.
- 4-byte network byte order message-length header.
- Maximum payload size of 4096 bytes.
- Graceful shutdown using Ctrl+C.

## System Architecture

The server is divided into two main execution components:

1. **Epoll Event Loop:** Handles network events, client connections, incoming requests and outgoing responses.
2. **Worker Thread Pool:** Processes requests independently of the networking event loop.

The Task Queue and Response Queue provide thread-safe communication between these components.

### Architecture Diagram

```text
                  TCP CLIENTS
                       |
                       |
                       v
              +------------------+
              |   SERVER SOCKET  |
              +------------------+
                       |
                       v
              +------------------+
              |  EPOLL EVENT LOOP |
              |                  |
              | Accept Clients   |
              | Read Requests    |
              | Send Responses   |
              +------------------+
                       |
                       | Incoming Requests
                       v
              +------------------+
              |    TASK QUEUE    |
              +------------------+
                       |
                       v
          +---------------------------+
          |       THREAD POOL         |
          |                           |
          | Worker 1  Worker 2        |
          | Worker 3  Worker 4        |
          |                           |
          +---------------------------+
                       |
                       | Completed Responses
                       v
              +------------------+
              |  RESPONSE QUEUE  |
              +------------------+
                       |
                       | eventfd notification
                       v
              +------------------+
              |  EPOLL EVENT LOOP |
              +------------------+
                       |
                       | Send Response
                       v
                  TCP CLIENTS
```

### Request Processing Flow

1. The server creates a TCP listening socket and registers it with epoll.
2. Epoll monitors the listening socket and connected client sockets.
3. When a new client connects, the server accepts the connection and registers the client socket with epoll.
4. When a client sends data, the event loop reads the incoming request.
5. The request is placed into the thread-safe Task Queue.
6. An available worker thread retrieves the request and processes it.
7. The worker prepares the response and places it into the Response Queue.
8. The worker notifies the event loop using eventfd.
9. Epoll detects the notification, and the event loop retrieves completed responses.
10. The event loop sends the response to the corresponding client.

This design keeps request processing separate from network event handling.

## Internal Modules

| Module | Responsibility |
|---|---|
| server.cpp | Server initialization, epoll event loop and overall coordination |
| epoll.cpp | Epoll-related operations and event monitoring |
| connection.cpp | Client connection state and connection management |
| task_queue.cpp | Thread-safe queue for incoming requests |
| thread_pool.cpp | Worker thread creation and request processing |
| response_queue.cpp | Thread-safe queue for completed responses |
| request_response.hpp | Request and response data structures |

### Module Responsibilities

**1. Server**

Acts as the main entry point and coordinates the different server components.

**2. Epoll**

Provides event notification for the listening socket and connected client sockets, allowing the server to monitor multiple connections.

**3. Connection**

Maintains the state and information associated with individual client connections.

**4. Task Queue**

Stores incoming requests until a worker thread is available to process them.

**5. Thread Pool**

Maintains four worker threads that retrieve tasks from the Task Queue and process requests concurrently.

**6. Response Queue**

Stores completed responses generated by worker threads until the event loop retrieves them.

**7. eventfd**

Provides a notification mechanism that wakes the epoll event loop when workers have completed processing responses.

## Project Structure

```text
Epoll-TCP-Server/
│
├── include/
│   ├── connection.hpp
│   ├── epoll.hpp
│   ├── request_response.hpp
│   ├── response_queue.hpp
│   ├── task_queue.hpp
│   └── thread_pool.hpp
│
├── src/
│   ├── client.cpp
│   ├── connection.cpp
│   ├── epoll.cpp
│   ├── response_queue.cpp
│   ├── server.cpp
│   ├── task_queue.cpp
│   └── thread_pool.cpp
│
├── .gitignore
└── README.md
```

## Message Protocol

The server uses a length-prefixed TCP message protocol.

Each message consists of:

- 4-byte message-length header.
- Message payload.

The header uses network byte order (big-endian).

The server and client use `htonl()` and `ntohl()` for conversion between host and network byte order.

Maximum supported payload: **4096 bytes**.

## Technologies Used

- Language: C++17
- Operating System: Linux
- Networking: TCP Socket Programming
- I/O Multiplexing: epoll
- Concurrency: POSIX Threads (pthreads)
- Notification: eventfd
- Synchronization: Mutexes and Condition Variables

## Compilation

Run the following commands from the project root directory.

### Compile Server

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude \
src/server.cpp \
src/epoll.cpp \
src/connection.cpp \
src/task_queue.cpp \
src/response_queue.cpp \
src/thread_pool.cpp \
-pthread -o server
```

### Compile Client

```bash
g++ -std=c++17 -Wall -Wextra \
src/client.cpp -o client
```

## Execution

Start the server:

```bash
./server
```

Open another terminal and run the client:

```bash
./client
```

The client connects to the server on port 8080.

Multiple messages can be exchanged over the same TCP connection. Type `exit` to disconnect the client.

## Future Improvements

- Performance benchmarking under different connection loads.
- Improved connection management.
- Further optimization of event-driven networking.
- Evaluation of scalability under high concurrency.

## Author

**Jayesh Khavanekar**

GitHub: [jayeshkhavanekar](https://github.com/jayeshkhavanekar)
