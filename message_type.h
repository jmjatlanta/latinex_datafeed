#pragma once

enum MessageType {
    LOGIN = 0x01, // both request and response
    LIST = 0x02, // both request and response
    ORDER = 0x03, // same in both directions
    SUBSCRIPTION = 0x04, // both request and response
    TICK = 0x05, // response only
    BBO = 0x06,
    L2 = 0x07,
    BAR = 0x08,
};
