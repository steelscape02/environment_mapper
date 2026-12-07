import serial
from enum import IntEnum, Enum
from dataclasses import dataclass
ser = serial.Serial('COM4', 115200)


@dataclass(frozen=True)
class Point:
    dist: int
    strength: int
    pan: int
    tilt: int

class Result(Enum):
    Valid = 0
    Invalid = 1
    NA = 2

class Status(IntEnum):
    SYNC1 = 0
    SYNC2 = 1
    DIST_L = 2
    DIST_H = 3
    STR_L = 4
    STR_H = 5
    PAN_L = 6
    PAN_H = 7
    TILT_L = 8
    TILT_H = 9
    CHECKSUM = 10

sync1_byte = 0x59
sync2_byte = 0x59

state = Status.SYNC1

frame = 0x0
checksum = 0
point: Point


def feed(byte) -> Point | None:
    global state, frame, checksum
    match state:
        case Status.SYNC1:
            if byte == sync1_byte:
                checksum = 0
                state=Status.SYNC2 
        case Status.SYNC2:
            if byte == sync2_byte: state=Status.DIST_L
            else: state=Status.SYNC1
        case s if Status.DIST_L <= s <= Status.TILT_H:
            frame |= byte << (8 * (s-Status.DIST_L))
            checksum ^= byte
            state = Status(s + 1)
        case Status.CHECKSUM:
            point = None
            if checksum == byte:
                point = Point(
                    dist=frame & 0xFFFF,
                    strength=(frame >> 16) & 0xFFFF,
                    pan=(frame >> 32) & 0xFFFF,
                    tilt=(frame >> 48) & 0xFFFF,
                )

            frame = 0
            state = Status.SYNC1
            return point

    return None
