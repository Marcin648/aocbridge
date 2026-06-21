#pragma once

#include <libserialport.h>
#include "types.hpp"

class PTT {
public:
    PTT() = default;
    ~PTT() = default;

    PTT(const PTT&) = delete;
    PTT& operator=(const PTT&) = delete;
    PTT(PTT&&) = delete;
    PTT& operator=(PTT&&) = delete;

    virtual bool get() = 0;
};