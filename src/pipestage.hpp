#pragma once
#include <thread>
#include <atomic>
#include <semaphore>
#include <functional>
#include <limits>
#include <memory>

#include <boost/lockfree/spsc_queue.hpp>
#include "types.hpp"

template<typename T_IN, typename T_OUT>
class PipeStage {
protected:
    std::shared_ptr<boost::lockfree::spsc_queue<T_IN>> input_queue;
    std::shared_ptr<boost::lockfree::spsc_queue<T_OUT>> output_queue;

    std::thread worker;
    std::atomic<bool> running = false;

    std::counting_semaphore<std::numeric_limits<u16>::max()> semaphore{0};
    std::function<void()> notify_next;

    void run() {
        while (running) {
            semaphore.acquire();
            if (!running) break;
            process();
        }
    }

    void notify() {
        semaphore.release();
    }

    bool consume(T_IN& input) {
        return input_queue->pop(input);
    }

    bool emit(T_OUT& output) {
        if (output_queue) {
            output_queue->push(output);
            if (notify_next) notify_next();
            return true;
        }
        return false;
    }

public:
    template<typename U_IN, typename U_OUT> friend class PipeStage;

    PipeStage(u16 queue_size = 4096) {
        input_queue = std::make_shared<boost::lockfree::spsc_queue<T_IN>>(queue_size);
    }

    ~PipeStage() {
        stop();
    }

    PipeStage(const PipeStage&) = delete;
    PipeStage& operator=(const PipeStage&) = delete;
    PipeStage(PipeStage&&) = delete;
    PipeStage& operator=(PipeStage&&) = delete;

    virtual void process() = 0;

    void start() {
        if (!running) {
            running = true;
            worker = std::thread(&PipeStage::run, this);
        }
    }

    void stop() {
        if (running) {
            running = false;
            semaphore.release();
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    template<typename T_NEXT_OUT>
    void connect(PipeStage<T_OUT, T_NEXT_OUT>& next_stage) {
        notify_next = [&next_stage]() {
            next_stage.notify();
        };
        output_queue = next_stage.input_queue;
    }

    bool push(const T_IN& item) {
        if (input_queue->push(item)) {
            notify();
            return true;
        }
        return false;
    }
};