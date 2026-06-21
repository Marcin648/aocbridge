#pragma once

#include <libserialport.h>
#include "types.hpp"
#include "ptt.hpp"

class PTTSerial : public PTT {
private:
    struct sp_port* port = nullptr;
    enum sp_signal old_signals;
    bool state = false;
public:
    PTTSerial() = default;
    ~PTTSerial() = default;

    PTTSerial(const PTT&) = delete;
    PTTSerial& operator=(const PTT&) = delete;
    PTTSerial(PTTSerial&&) = delete;
    PTTSerial& operator=(PTTSerial&&) = delete;

    bool open(const char* device);
    bool close();

    bool get() override;
};