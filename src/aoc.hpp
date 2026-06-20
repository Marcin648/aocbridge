#pragma once

#include <vector>
#include <libserialport.h>
#include "types.hpp"

class AOC {
private:
    struct sp_port* port = nullptr;

    std::vector<u8> send_buffer;
    std::vector<u8> recv_buffer;
    usize frames = 0;

    bool connected = false;
    u32 timeout = 1000;
public:
    const u8 AOC_SYNC = 0x7E;
    const u8 AOC_ESCAPE = 0x7D;
    const u8 AOC_XOR = 0x20;

    enum class AOC_TYPE : u8 {
        DATA = 0x00,
        END = 0x01,
        ACK = 0x02,
        UNKNOWN = 0xFF
    };

    AOC() = default;
    ~AOC() = default;

    bool open(const char* device);
    bool close();

    bool send(AOC_TYPE type, const u8* payload, usize size);
    
    AOC_TYPE recv(u8* dest, usize dest_size, usize& payload_size);
    void flush_tx();
    void flush_rx();

    void set_timeout(u32 timeout);
};