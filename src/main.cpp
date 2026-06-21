#include <cstdio>
#include <cmath>
#include <thread>
#include <chrono>

#include <CLI/CLI.hpp>
#include <sbc/sbc.h>
#include <boost/lockfree/spsc_queue.hpp>

#include "pipestage.hpp"

#include "types.hpp"
#include "aoc.hpp"
#include "audio.hpp"
#include "pttserial.hpp"
#include "pttfldigi.hpp"

constexpr usize SAMPLE_RATE = 32000;
constexpr usize AUDIO_BLOCK_SIZE = 512;


using sbc_frame = std::array<u8, 40>;
using pcm_frame = std::array<s16, AUDIO_BLOCK_SIZE>;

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
            fprintf(stderr, "Failed to open AOC device: %s\n", device);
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

int main(int argc, char** argv){
    CLI::App cli{"AOC Bridge - AOC Radio audio transmiter bridge"};

    std::string rfcomm_device = "/dev/rfcomm0";
    std::string ptt_device = "/dev/ttyACM0";
    std::string ptt_type = "serial";
    std::string fldigi_host = "127.0.0.1";
    u16 fldigi_port = 7362;

    cli.add_option("-r,--rfcomm", rfcomm_device, "RFCOMM/BT AOC device path")->capture_default_str();
    cli.add_option("-t,--ptt-type", ptt_type, "PTT type: serial or fldigi")->capture_default_str();
    cli.add_option("-p,--ptt", ptt_device, "PTT serial device path")->capture_default_str();
    cli.add_option("--fldigi-host", fldigi_host, "fldigi XML-RPC host")->capture_default_str();
    cli.add_option("--fldigi-port", fldigi_port, "fldigi XML-RPC port")->capture_default_str();

    CLI11_PARSE(cli, argc, argv);

    AudioInput audio;
    if (!audio.open(SAMPLE_RATE, AUDIO_BLOCK_SIZE)) {
        fprintf(stderr, "Failed to open audio input\n");
        return 1;
    }

    SbcEncoderStage encoder;
    AocSenderStage aoc_sender(rfcomm_device.c_str());

    encoder.connect(aoc_sender);

    encoder.start();
    aoc_sender.start();

    std::unique_ptr<PTT> ptt;
    if (ptt_type == "fldigi") {
        auto ptt_fldigi = std::make_unique<PTTfldigi>();
        if (!ptt_fldigi->open(fldigi_host.c_str(), fldigi_port)) {
            fprintf(stderr, "Failed to open PTT fldigi client\n");
            return 1;
        }
        ptt = std::move(ptt_fldigi);
    } else {
        auto ptt_serial = std::make_unique<PTTSerial>();
        if (!ptt_serial->open(ptt_device.c_str())) {
            fprintf(stderr, "Failed to open PTT serial device\n");
            return 1;
        }
        ptt = std::move(ptt_serial);
    }

    while (true) {
        pcm_frame pcm;
        if (!audio.read(pcm.data(), pcm.size())) {
            fprintf(stderr, "Failed to read audio data\n");
            break;
        }

        if (ptt->get()) {
            encoder.push(pcm);
        }
    }
    
    sbc_frame end_frame = {0};
    aoc_sender.push(end_frame);

    encoder.stop();
    aoc_sender.stop();

    return 0;
}
