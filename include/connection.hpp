
#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include <string>
#include <cstddef>

using namespace std;

struct ClientConnection {

    int client_fd;

    bool connected;

    // Incoming data
    string input_buffer;

    // Outgoing data
    string output_buffer;

    // Request header tracking
    size_t header_received;

    // Request payload tracking
    size_t payload_length;
    size_t payload_received;

    // Response tracking
    size_t response_sent;

    ClientConnection(int fd);
};

#endif
