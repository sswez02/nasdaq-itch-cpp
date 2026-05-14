#include "spsc_queue.h"

#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

constexpr size_t QUEUE_SIZE = 65536;
constexpr size_t TEST_COUNT = 100'000'000;  // 100M pushes

SPSCQueue<uint64_t, QUEUE_SIZE> queue;
std::atomic<bool> producer_done{false};

void producer() {
    for (size_t i = 0; i < TEST_COUNT; ++i) {
        while (!queue.try_push(i)) {
            // queue full
        }
    }
    producer_done.store(true, std::memory_order_release);
}

void consumer(std::atomic<bool>* ok, uint64_t* count_out) {
    uint64_t expected = 0;
    uint64_t received_count = 0;

    while (true) {
        uint64_t value;
        if (queue.try_pop(value)) {
            if (value != expected) {
                std::cerr << "MISMATCH at " << expected
                          << " got " << value << "\n";
                ok->store(false, std::memory_order_release);
                return;
            }
            ++expected;
            ++received_count;
        } else {
            if (producer_done.load(std::memory_order_acquire) &&
                queue.size() == 0) {
                break;
            }
        }
    }
    *count_out = received_count;
}

int main() {
    std::cout << "Starting SPSC test: " << TEST_COUNT << " items\n";

    std::atomic<bool> ok{true};
    uint64_t received = 0;

    auto t0 = std::chrono::steady_clock::now();

    std::thread cons(consumer, &ok, &received);
    std::thread prod(producer);

    prod.join();
    cons.join();

    auto t1 = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(t1 - t0).count();

    std::cout << "Ordering correct:    " << (ok.load() ? "YES" : "NO") << "\n";
    std::cout << "Items received:      " << received << "\n";
    std::cout << "Wall time:           " << elapsed << " s\n";
    std::cout << "Throughput:          " << (TEST_COUNT / elapsed) / 1e6 << " M items/sec\n";
    std::cout << "Per-item:            " << (elapsed * 1e9 / TEST_COUNT) << " ns\n";

    return ok.load() ? 0 : 1;
}
