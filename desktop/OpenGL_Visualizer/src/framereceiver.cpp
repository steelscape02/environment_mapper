#include "framereceiver.h"
#include "windows.h"
#include <stdio.h>

using namespace std;


Result FrameReceiver::feed(uint64_t byte) {
    switch(state_){
        case Status::SYNC1:
            if(byte == sync1_byte){
                checksum = 0;
                state_=Status::SYNC2; 
            }
            break;
        case Status::SYNC2:
            if(byte == sync2_byte) state_ = Status::DIST_L;
            else state_=Status::SYNC1;
            break;
        case Status::DIST_L:
        case Status::DIST_H:
        case Status::STR_L:
        case Status::STR_H:
        case Status::PAN_L:
        case Status::PAN_H:
        case Status::TILT_L:
        case Status::TILT_H:
            frame |=  byte << (8 * (static_cast<int>(state_)
                     - static_cast<int>(Status::DIST_L)));
            checksum ^= byte;
            state_ = Status(static_cast<int>(state_) + 1);
            break;
        case Status::CHECKSUM:
            if(checksum == byte){
                frame_.distance = frame & 0xFFFF;
                frame_.strength = (frame >> 16) & 0xFFFF;
                frame_.pan      = (frame >> 32) & 0xFFFF;
                frame_.tilt     = (frame >> 48) & 0xFFFF;
                frame = 0x0;
                state_ = Status::SYNC1;
                return Result::Valid;
            } 
            else{
                frame = 0x0;
                state_ = Status::SYNC1;
                return Result::Invalid;
            }
        default:
            return Result::Invalid;
    }
    return Result::None;
}