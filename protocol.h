#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define TYPE_SETUP    0
#define TYPE_DATA     1
#define TYPE_TEARDOWN 2

#pragma pack(push, 1)

// Bản tin Connection Setup (Type = 0)
struct MsgSetup {
    uint32_t type;
    uint32_t ip;   // 4 bytes (IPv4)
    uint16_t port; // 2 bytes (Port)
};

// Header của bản tin Data Exchange (Type = 1)
struct MsgDataHeader {
    uint32_t type;
    uint32_t length;
};

// Bản tin Connection Teardown (Type = 2)
struct MsgTeardown {
    uint32_t type;
};

#pragma pack(pop)

#endif