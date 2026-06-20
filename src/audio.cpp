#include "audio.hpp"

bool AudioInput::open(usize sample_rate, usize frames_per_buffer) {
    PaError err = Pa_Initialize();
    if (err != paNoError) return false;

    input_params.device = Pa_GetDefaultInputDevice();
    if (input_params.device == paNoDevice) return false;

    input_params.channelCount = 1;
    input_params.sampleFormat = paInt16;
    input_params.suggestedLatency = Pa_GetDeviceInfo(input_params.device)->defaultLowInputLatency;
    input_params.hostApiSpecificStreamInfo = nullptr;

    err = Pa_OpenStream(&stream, &input_params, nullptr, sample_rate, frames_per_buffer, paClipOff, nullptr, nullptr);
    if (err != paNoError) return false;

    err = Pa_StartStream(stream);
    return err == paNoError;
}

bool AudioInput::close() {
    if (!stream) return false;

    PaError err = Pa_StopStream(stream);
    if (err != paNoError) return false;

    err = Pa_CloseStream(stream);
    stream = nullptr;

    Pa_Terminate();
    return err == paNoError;
}

bool AudioInput::read(s16* buffer, usize frames) {
    if (!stream) return false;

    PaError err = Pa_ReadStream(stream, buffer, frames);
    return err == paNoError;
}