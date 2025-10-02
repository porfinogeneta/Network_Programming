#include "Frame.h"


// hasTimedOut method definition
bool Frame::hasTimedOut(int timeout_ms) const {
    if (!ack) {
        auto now = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::milliseconds>(now - sent_time).count();
        return elapsed > timeout_ms;
    }
    return false;
}

// updateSentTime method definition
void Frame::updateSentTime() {
    sent_time = chrono::steady_clock::now();
    is_timeout = false;
}