#ifndef FRAME_H
#define FRAME_H

#include <chrono>
#include <ratio>

using namespace std;

struct Frame {
    int start;
    int length;
    bool ack;
    chrono::steady_clock::time_point sent_time;
    bool is_timeout;
    vector<u_int8_t> frame_binary_data;

    Frame() : start(0), length(0), ack(false), is_timeout(false) {}

    Frame(int s, int len, bool a) : start(s), length(len), ack(a), is_timeout(false) {}

    bool hasTimedOut(int timeout_ms) const;

    void updateSentTime();
};

#endif // FRAME_H