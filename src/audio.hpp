#pragma once

#include <portaudio.h>

#include "types.hpp"

class AudioInput {
private:
    PaStream* stream = nullptr;
    PaStreamParameters input_params;
public:

    AudioInput() = default;
    ~AudioInput() {
        close();
    };

    AudioInput(const AudioInput&) = delete;
    AudioInput& operator=(const AudioInput&) = delete;
    AudioInput(AudioInput&&) = delete;
    AudioInput& operator=(AudioInput&&) = delete;

    bool open(usize sample_rate, usize frames_per_buffer);
    bool close();

    bool read(s16* buffer, usize frames);
};