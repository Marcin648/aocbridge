#include "ptt.hpp"

#include <stdio.h>

bool PTT::open(const char* device) {
    if (port) this->close();

    if (sp_get_port_by_name(device, &port) != SP_OK) {
        return false;
    }

    if (sp_open(port, SP_MODE_READ_WRITE) != SP_OK) {
        sp_free_port(port);
        port = nullptr;
        return false;
    }

    return true;
}

bool PTT::close() {
    if (!port) return false;

    sp_close(port);
    sp_free_port(port);
    port = nullptr;
    return true;
}

bool PTT::get() {
    enum sp_signal signals;
    if (!port) return false;
    sp_get_signals(port, &signals);
    return signals & SP_SIG_DSR;
}