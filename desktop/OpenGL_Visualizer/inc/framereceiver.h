#pragma once
#include <cstdint>
#include <cstddef>

struct Frame {
    uint16_t distance;
    uint16_t strength;
    uint16_t pan;
    uint16_t tilt;
};



enum class Result { None, Valid, Invalid };

class FrameReceiver {
public:
    Result feed(uint64_t byte);
    const Frame& getFrame() const { return frame_; }
private:

    //TODO: Impose a lock on frame retrieval to ensure completeness
    enum class Status {
        SYNC1,  SYNC2,
        DIST_L, DIST_H,
        STR_L,  STR_H,
        PAN_L,  PAN_H,
        TILT_L, TILT_H,
        CHECKSUM
    } state_ = Status::SYNC1;
    uint16_t sync1_byte = 0x59;
    uint16_t sync2_byte = 0x59;
    uint64_t frame = 0x0;
    Frame frame_;
    uint16_t checksum = 0;
};