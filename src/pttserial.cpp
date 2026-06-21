#include "pttserial.hpp"

#include <stdio.h>

bool PTTSerial::open(const char* device) {
    if (port) this->close();

    if (sp_get_port_by_name(device, &port) != SP_OK) {
        return false;
    }

    if (sp_open(port, SP_MODE_READ_WRITE) != SP_OK) {
        fprintf(stderr, "Failed to open PTT serial port: %s\n", device);
        sp_free_port(port);
        port = nullptr;
        return false;
    }
    fprintf(stderr, "Opened PTT serial port: %s\n", device);

    sp_get_signals(port, &old_signals);

    return true;
}

bool PTTSerial::close() {
    if (!port) return false;

    sp_close(port);
    sp_free_port(port);
    port = nullptr;
    return true;
}

bool PTTSerial::get() {
    enum sp_signal signals;
    if (!port) return false;
    sp_get_signals(port, &signals);
    if (state || (signals != old_signals)) {
        old_signals = signals;
        return state = signals & SP_SIG_DSR;
    }
    return state = false;
}