
#include "connection.hpp"

ClientConnection::ClientConnection(int fd) {

    client_fd = fd;

    connected = true;

    input_buffer.clear();

    output_buffer.clear();

    header_received = 0;

    payload_length = 0;

    payload_received = 0;

    response_sent = 0;
}
