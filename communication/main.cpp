#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <fstream>
#include <chrono>


#include "utils.h"
#include "SelectiveClient.cpp"
#include "Frame.h"

using namespace std;

#define MAXLINE 256




bool isValidIpAddress(const string& ip) {
    struct sockaddr_in sa;
    // Try to convert IP string to binary form
    return inet_pton(AF_INET, ip.c_str(), &(sa.sin_addr)) != 0;
}

bool isValidPort(const string& port) {
    char* endptr;
    long value = strtol(port.c_str(), &endptr, 10);
    
    // Check if the entire string was a number and within valid port range
    if (*endptr != '\0' || value <= 0 || value > 65535) {
        return false;
    }
    return true;
}

bool isPositiveInteger(const string& str) {
    char* endptr;
    long value = strtol(str.c_str(), &endptr, 10);
    
    // Check if the entire string was a number and is positive
    if (*endptr != '\0' || value <= 0) {
        return false;
    }
    return true;
}





void printUsage(){
    cerr << "Usage: ./transport ip port output_file bytes\n";
}


int main(int argc, char* argv[])
{

    if (argc < 5){
        printUsage();
        return 1;
    }

    string ip = argv[1];
    string port = argv[2];
    string output_file = argv[3];
    string bytes = argv[4];


    // Validate IP address
    if (!isValidIpAddress(ip)) {
        cerr << "Error: Invalid IP address format. Please use dot notation (e.g., 192.168.1.1)\n";
        printUsage();
        return 1;
    }
    
    // Validate port number
    if (!isValidPort(port)) {
        cerr << "Error: Invalid port number. Port must be between 1 and 65535\n";
        printUsage();
        return 1;
    }
    
    // Validate bytes argument
    if (!isPositiveInteger(bytes)) {
        cerr << "Error: Invalid bytes value. Must be a positive integer\n";
        printUsage();
        return 1;
    }


    // SELECTIVE APPROACH
    int WINDOWSIZE = 1000;
    SelectiveClient client(ip, port);

    

    int bytes_to_get = stoi(bytes);


    // we can divide bytes amount that we need to fetch to upmost 10 million pieces
    // length can be minimally 0 and maximally 1000, we employ greedy approach
    // of getting as much data as possible with as little requests as possible
    int MAX_FRAME_SIZE = 1000;
    int full_frames = bytes_to_get / MAX_FRAME_SIZE;
    int remaining_bytes = bytes_to_get % MAX_FRAME_SIZE;
    int total_frames = full_frames + (remaining_bytes > 0 ? 1 : 0);

    
    // for the sake of implementation smallest window is the one
    // having all total_frames, if there isn't enough total frames
    if (total_frames < WINDOWSIZE){
        WINDOWSIZE = total_frames;
    }

    // frames
    Frame frames_arr[WINDOWSIZE];

    vector<bool> is_frame_received(total_frames, false);
    vector<vector<uint8_t>> buffer_data(total_frames);
   

    // initialize frames
    for (int i = 0; i < WINDOWSIZE; i++){
        frames_arr[i] = Frame(-1, 0, false);
    }


     // Clear and open the output file in binary mode
     ofstream outfile(output_file, ios::binary | ios::trunc);
     if (!outfile.is_open()) {
         ERROR("Error: Unable to open output file for writing");
     }


    
    int base = 0; // first unacknowledged frame
    int total_ack = 0;

    while (total_ack < total_frames){


        for (int i = 0; i < WINDOWSIZE; i++){

            int frame_idx = base + i;

            // don't send for non existing frames
            if (frame_idx >= total_frames){
                break;
            }


            bool should_send = false;

            // reset frame data if it has the old content
            if (frames_arr[i].start != frame_idx * MAX_FRAME_SIZE){
                frames_arr[i].start = frame_idx * MAX_FRAME_SIZE;
                // length is either MAX_FRAME_SIZE or remaining bytes
                frames_arr[i].length = (frame_idx == full_frames && remaining_bytes > 0) ? 
                                        remaining_bytes : MAX_FRAME_SIZE;
                frames_arr[i].ack = false;
                should_send = true;
            }
            // was never send and is not acknowledged
            else if (frames_arr[i].sent_time.time_since_epoch().count() == 0 && !frames_arr[i].ack) {
                should_send = true;
            // has timed out and was not acknowledged
            } else if (frames_arr[i].hasTimedOut(client.TIMEOUT_MS) && !frames_arr[i].ack) {
                should_send = true;
            }
        
            if (should_send) {
                 client.sendPacket(frames_arr[i]);
                 frames_arr[i].updateSentTime();
            }

        }

       

        // acknowledge frame
        bool acked = client.receiveAck(10, frames_arr, WINDOWSIZE);

        
        // some frame was acknowledged
        if (acked){
            
            for (int i = 0; i < WINDOWSIZE; i++){
                if (frames_arr[i].ack){

                    int frame_idx = frames_arr[i].start / MAX_FRAME_SIZE;

                    // process if not yet received
                    if (!is_frame_received[frame_idx]) {
                        is_frame_received[frame_idx] = true;
                        buffer_data[frame_idx] = frames_arr[i].frame_binary_data;
                        total_ack++;
                        
                        cout << (static_cast<double>(total_ack) / total_frames * 100) << "% complete" << endl;
                    }
                }
            }

            // slide window if base frame is acknowledged
            while (base < total_frames && is_frame_received[base]) {

                // save data on each window slide, to save memory
                outfile.write(reinterpret_cast<const char*>(buffer_data[base].data()), 
                             buffer_data[base].size());
                
                // clear this frame's data to free memory
                buffer_data[base].clear();
                buffer_data[base].shrink_to_fit();

                base++;
            }

        }       
    }

    outfile.close();

       
}