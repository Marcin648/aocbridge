#pragma once

#include <libserialport.h>
#include "types.hpp"

class PTT {
private:
    struct sp_port* port = nullptr;
    enum sp_signal old_signals;
public:
    PTT() = default;
    ~PTT() = default;

    PTT(const PTT&) = delete;
    PTT& operator=(const PTT&) = delete;
    PTT(PTT&&) = delete;
    PTT& operator=(PTT&&) = delete;

    bool open(const char* device);
    bool close();

    bool get();
};