#include "aoc.hpp"

bool AOC::open(const char* device) {
    if (connected) this->close();

    if (sp_get_port_by_name(device, &port) != SP_OK) {
        return false;
    }

    if (sp_open(port, SP_MODE_READ_WRITE) != SP_OK) {
        sp_free_port(port);
        port = nullptr;
        return false;
    }

    connected = true;
    return true;
}

bool AOC::close() {
    if (!connected) return false;

    sp_close(port);
    sp_free_port(port);
    port = nullptr;
    connected = false;
    return true;
}

bool AOC::send(AOC_TYPE type, const u8* payload, usize size) {
    if (!connected) return false;
    send_buffer.push_back(AOC_SYNC);
    send_buffer.push_back(static_cast<u8>(type));

    for (usize i = 0; i < size; i++) {
        if (payload[i] == AOC_SYNC || payload[i] == AOC_ESCAPE) {
            send_buffer.push_back(AOC_ESCAPE);
            send_buffer.push_back(payload[i] ^ AOC_XOR);
        } else {
            send_buffer.push_back(payload[i]);
        }
    }
    send_buffer.push_back(AOC_SYNC);
    sp_return result = sp_blocking_write(port, send_buffer.data(), send_buffer.size(), timeout);
    send_buffer.clear();
    return result == SP_OK;
}

AOC::AOC_TYPE AOC::recv(u8* dest, usize dest_size, usize& payload_size) {
    if (!connected) return AOC_TYPE::UNKNOWN;

    this->recv_buffer.clear();

    bool sync = false;
    while (true) {
        u8 byte;
        if (sp_blocking_read(this->port, &byte, 1, this->timeout) < 0) { //TODO: chunks
            return AOC_TYPE::UNKNOWN;
        }

        if (!sync) {
            if (byte == AOC_SYNC) {
                sync = true;
            }
            continue;
        } else if (byte == AOC_SYNC) {
            break;
        }

        this->recv_buffer.push_back(byte);
    }

    if (this->recv_buffer.empty()) return AOC_TYPE::UNKNOWN;

    AOC_TYPE type = static_cast<AOC_TYPE>(recv_buffer[0]);
    usize offset = 0;
    for (size_t i = 1; i < this->recv_buffer.size(); i++) {
        if(offset >= dest_size) break;
        if (this->recv_buffer[i] == AOC_ESCAPE && i + 1 < recv_buffer.size()) {
            dest[offset++] = this->recv_buffer[++i] ^ AOC_XOR;
        } else {
            dest[offset++] = this->recv_buffer[i];
        }
    }

    payload_size = offset;
    return type;
}

void AOC::flush_tx() {
    if (!connected) return;
    sp_flush(port, SP_BUF_OUTPUT);
}

void AOC::flush_rx() {
    if (!connected) return;
    sp_flush(port, SP_BUF_INPUT);
}

void AOC::set_timeout(u32 timeout) {
    this->timeout = timeout;
}