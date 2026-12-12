
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <cstring>
#include <string>
#include <cstdint>
#include <cerrno>

using namespace std;

const uint32_t MAX_PAYLOAD = 4096;

//Send all bytes
bool sendAll(int fd, const char* data, size_t length) {
    size_t total_sent = 0;

    while (total_sent < length) {
        ssize_t bytes_sent = send(fd, data + total_sent, length - total_sent, 0);
        if (bytes_sent <= 0) {
            return false;
        }
        total_sent += bytes_sent;
    }
    return true;
}

//Receive exact number of bytes
bool recvAll(int fd, char* buffer, size_t length) {
    size_t total_received = 0;

    while (total_received < length) {
        ssize_t bytes_received = recv(fd, buffer + total_received, length - total_received, 0);
        if (bytes_received <= 0) {
            return false;
        }
        total_received += bytes_received;
    }

    return true;
}


int main() {
    //Create TCP socket
    int client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd == -1) {
        cerr << "Socket creation failed\n";
        return 1;
    }


    //Connect to server
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);

    if (inet_pton(AF_INET,"127.0.0.1", &server_addr.sin_addr) != 1) {
        cerr << "Invalid server address\n";
        close(client_fd);
        return 1;
    }

    if (connect(client_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        cerr << "Connection failed: " << strerror(errno) << "\n";
        close(client_fd);
        return 1;
    }
    cout << "Connected to server\n";


    //Persistent request-response loop
    while (true) {
        string message;
        cout << "\nEnter message (type exit to quit): ";

        if (!getline(cin, message)) {
            break;
        }

        if (message == "exit") {
            break;
        }

        if (message.size() > MAX_PAYLOAD) {
            cerr << "Message exceeds 4096 bytes\n";
            continue;
        }


        //Encode message header
        uint32_t length = htonl(static_cast<uint32_t>(message.size()));


        //Send header and payload
        if (!sendAll(client_fd, reinterpret_cast<char*>(&length), sizeof(length))) {
            cerr << "Failed to send header\n";
            break;
        }

        if (!message.empty() && !sendAll(client_fd, message.data(), message.size())) {
            cerr << "Failed to send payload\n";
            break;
        }


        //Receive response header
        uint32_t response_length;
        if (!recvAll(client_fd, reinterpret_cast<char*>(&response_length), sizeof(response_length))) {
            cerr << "Failed to receive response header\n";
            break;
        }


        //Decode response length
        response_length = ntohl(response_length);
        if (response_length > MAX_PAYLOAD) {
            cerr << "Invalid response length\n";
            break;
        }


        //Receive response payload
        string response(response_length, '\0');
        if (response_length > 0 && !recvAll(client_fd, response.data(), response_length)) {
            cerr << "Failed to receive response payload\n";
            break;
        }
        cout << "Server response: " << response << "\n";
    }


    //Close connection
    close(client_fd);
    cout << "Client disconnected\n";

    return 0;
}
