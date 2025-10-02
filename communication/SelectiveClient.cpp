#include <iostream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <chrono>
#include <thread>
#include <random>
#include <poll.h>
#include <errno.h>
#include <fcntl.h>

// project packages
#include "utils.h"
#include "Frame.h"



using namespace std;


class SelectiveClient {
private:
    int sock_fd;
    struct sockaddr_in server_addr;
    string ip;
    string port;
    

    // const int TIMEOUT_MCS = 150;


    bool connectToServer(){

        // AF_INET - use IPv4; SOCK_DGRAM - use UDP; 0 - default protocol
        sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock_fd < 0)
            ERROR("socket error");
    
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
    
        char* endptr;
        long PORT = strtol(port.c_str(), &endptr, 10);

        // get flags from socket
        int flags = fcntl(sock_fd, F_GETFL, 0);
        if (flags == -1) ERROR("fcntl F_GETFL error");
        // set non blocking flag
        if (fcntl(sock_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
            ERROR("fcntl F_SETFL O_NONBLOCK error");
        }
    
        server_addr.sin_port = htons(PORT);
        if (inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr) <= 0){
            ERROR("Unable to connect");
            return false;
        }
    
        // cout << "Connected to " << ip << ":" << port << endl;
        return true;
    }



    void extract_start_length_binary_data(const char recv_buffer[], int recv_len, string& start_length, vector<uint8_t>& binary_data) {

        start_length.clear();
        binary_data.clear();

        int separator_id = -1;
        
        // Search for the separator within the received data length
        for (int i = 0; i < recv_len; ++i) {
            if (recv_buffer[i] == '\n') {
                separator_id = i;
                break; 
            }
        }

        if (separator_id == -1) {
            ERROR("Warning: Separator '\\n' not found in received data.");
        }

        for (int j = 0; j < separator_id; j++) {
            start_length += recv_buffer[j];
        }

    
        for (int k = separator_id + 1; k < recv_len; k++) {
            binary_data.push_back(static_cast<uint8_t>(recv_buffer[k]));
        }
    }




public:

    const int TIMEOUT_MS = 1500;
    SelectiveClient(const string& ipAddress, const string& portNumber) 
        : sock_fd(-1), ip(ipAddress), port(portNumber) {
        if (!connectToServer()) {
            ERROR("Failed to connect to server");
        }
    }


    void sendPacket(Frame& frame){

        // the pair of start and length identifies current request
        // string waiting_for = "DATA " + to_string(start) + " " + to_string(length);
        
        string message = "GET " + to_string(frame.start) + " " + to_string(frame.length) + "\n";

        ssize_t bytes_sent = sendto(sock_fd, message.c_str(), message.length(), 0, (struct sockaddr*)&server_addr, sizeof(server_addr));

        if (bytes_sent < 0) {
                ERROR("Error sending GET request");
        }

    }


    bool receiveAck(int timeout_ms, Frame frames_arr[], int window_size){


        const size_t MAX_RESPONSE_SIZE = 1024;
        char recv_buffer[MAX_RESPONSE_SIZE];


        struct sockaddr_in from_addr;
        socklen_t from_len = sizeof(from_addr);


        // Set up poll
        struct pollfd poll_fd;
        poll_fd.fd = sock_fd;
        poll_fd.events = POLLIN;


        int poll_result = poll(&poll_fd, 1, timeout_ms);

        if (poll_result == 0) {
            return false;
        } else if (poll_result < 0) {
            if (errno == EINTR) {
                return false;
            }
            ERROR("Poll error in receiveAck");
            return false;
        }

        if (poll_fd.revents & POLLIN){
            ssize_t bytes_received = recvfrom(sock_fd, recv_buffer, MAX_RESPONSE_SIZE, 0,
                (struct sockaddr*)&from_addr, &from_len);

            if (bytes_received < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    // No data available, not an error
                    return false;
                }
                ERROR("Error receiving data");
            }
            
            // string like "start length" that can identify request
            string start_length;
            vector<u_int8_t> binary_data;
            extract_start_length_binary_data(recv_buffer, bytes_received, start_length, binary_data);


            for (int i = 0; i < window_size; i++){
                // check if the acknowledge fits certain frame
                string waiting_for = "DATA " + to_string(frames_arr[i].start) + " " + to_string(frames_arr[i].length);
                if (waiting_for == start_length){
                    // update binary data only for not acknowledged yet
                    frames_arr[i].ack = true;
                    frames_arr[i].frame_binary_data = binary_data;
                    return true;
                }
            }

            return false;
        }
        return false;
    }
};