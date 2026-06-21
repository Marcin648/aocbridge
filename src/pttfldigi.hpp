#pragma once

#include <atomic>
#include <thread>
#include <chrono>

#include "types.hpp"
#include "ptt.hpp"

class PTTfldigi : public PTT {
private:
    bool state = false;

    std::string host;
    u16 port;

    std::string rpc_method_main_get_trx_status;

    std::chrono::milliseconds poll_interval = std::chrono::milliseconds(10);
    std::atomic<bool> running = false;
    std::thread server_thread;
    void thread_func();
public:
    PTTfldigi();
    ~PTTfldigi();

    PTTfldigi(const PTTfldigi&) = delete;
    PTTfldigi& operator=(const PTTfldigi&) = delete;
    PTTfldigi(PTTfldigi&&) = delete;
    PTTfldigi& operator=(PTTfldigi&&) = delete;

    bool open(const char* host, u16 port);
    bool close();

    bool get() override;
};