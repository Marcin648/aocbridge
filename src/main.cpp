#include <cstdio>
#include <cmath>
#include <thread>
#include <chrono>

#include <sbc/sbc.h>
#include <boost/lockfree/spsc_queue.hpp>

#include "pipestage.hpp"

#include "types.hpp"
#include "aoc.hpp"
#include "audio.hpp"
#include "ptt.hpp"

using sbc_frame = std::array<u8, 40>;
using pcm_frame = std::array<s16, 4096>;

class SbcEncoderStage : public PipeStage<pcm_frame, sbc_frame> {
private:
    sbc_t sbc;
public:
    SbcEncoderStage() {
        sbc_init(&sbc, 0);
        sbc.frequency = SBC_FREQ_32000;
        sbc.blocks = SBC_BLK_16;
        sbc.subbands = SBC_SB_8;
        sbc.mode = SBC_MODE_MONO;
        sbc.allocation = SBC_AM_LOUDNESS;
        sbc.bitpool = 16;
        sbc.endian = SBC_LE;

        printf("SBC frame length: %zu bytes\n", sbc_get_frame_length(&sbc));
        printf("SBC frame duration: %.2f ms\n", sbc_get_frame_duration(&sbc) / 1000.0);
        printf("SBC codesize: %zu bytes\n", sbc_get_codesize(&sbc));
    }

    ~SbcEncoderStage() {
        sbc_finish(&sbc);
    }

    SbcEncoderStage(const SbcEncoderStage&) = delete;
    SbcEncoderStage& operator=(const SbcEncoderStage&) = delete;
    SbcEncoderStage(SbcEncoderStage&&) = delete;
    SbcEncoderStage& operator=(SbcEncoderStage&&) = delete;

    void process() override {
        pcm_frame input;
        while (consume(input)) {
            ssize written = 0;
            ssize offset = 0;
            while (offset < input.size()) {
                sbc_frame output;
                ssize encoded = sbc_encode(&sbc, input.data() + offset, (input.size() - offset) * sizeof(s16),
                                        output.data(), output.size(), &written);
                if (encoded < 0) {
                    fprintf(stderr, "SBC encode error %zd\n", encoded);
                    break;
                }
                offset += encoded / sizeof(s16);
                emit(output);
            }
        }
    }
};


class AocSenderStage : public PipeStage<sbc_frame, bool> {
private:
    AOC aoc;
public:
    AocSenderStage(const char* device) {
        if (!aoc.open(device)) {
            fprintf(stderr, "Failed to open AoC device: %s\n", device);
        }
    }

    ~AocSenderStage() {
        aoc.close();
    }

    AocSenderStage(const AocSenderStage&) = delete;
    AocSenderStage& operator=(const AocSenderStage&) = delete;
    AocSenderStage(AocSenderStage&&) = delete;
    AocSenderStage& operator=(AocSenderStage&&) = delete;

    void process() override {
        sbc_frame input;
        while(consume(input)) {
            aoc.send(AOC::AOC_TYPE::DATA, input.data(), input.size());
        }
    }
};

int main(int, char**){

    AudioInput audio;
    if (!audio.open(32000, 4096)) {
        fprintf(stderr, "Failed to open audio input\n");
        return 1;
    }

    SbcEncoderStage encoder;
    AocSenderStage aoc_sender("/dev/rfcomm1");

    encoder.connect(aoc_sender);

    encoder.start();
    aoc_sender.start();

    PTT ptt;
    if (!ptt.open("/dev/ttyACM1")) {
        fprintf(stderr, "Failed to open PTT device\n");
        return 1;
    }

    while (true) {
        pcm_frame pcm;
        if (!audio.read(pcm.data(), pcm.size())) {
            fprintf(stderr, "Failed to read audio data\n");
            break;
        }

        if (ptt.get()) {
            encoder.push(pcm);
        }
    }

    
    sbc_frame end_frame = {0};
    aoc_sender.push(end_frame);

    encoder.stop();
    aoc_sender.stop();

    return 0;
}
