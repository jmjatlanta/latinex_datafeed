#pragma once

enum MessageType {
    LOGIN = 0x01, // both request and response
    LIST = 0x02, // both request and response
    ORDER = 0x03, // same in both directions
    SUBSCRIPTION = 0x04, // both request and response
    TICK = 0x05, // response only
    BBO = 0x06, // response only
    L2 = 0x07, // response only
    BAR = 0x08, // response only
    STOCK = 0x09, // both request and response
    ACCOUNT = 0x10, // both request and response
    INDIVIDUAL_ORDER = 0x11, // a single (new) order
    STOCK_LIST = 0x12,
    LIST_ADD = 0x13, // add to a list
    LIST_REMOVE = 0x14, // remove from a list
    REGISTER = 0x15, // register for a new account
    SINGLE_ACCOUNT_UPDATE = 0x16, // account updated
};
