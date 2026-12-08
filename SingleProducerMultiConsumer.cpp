#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <iostream>
#include <thread>
#include <vector>

// ONE producer, multiple consumers. Each item goes to exactly one consumer.
template <typename T, std::size_t N>
class SpmcRing
{
    static_assert(N >= 2 && (N & (N - 1)) == 0, "N must be a power of two >= 2");

public:
    SpmcRing()
    {
        for (std::size_t i = 0; i < N; ++i)
            arr[i].seq.store(i, std::memory_order_relaxed);
    }

    bool push(const T& d)                                    // producer thread only
    {
        Slot& slot = arr[tail & mask];
        if (slot.seq.load(std::memory_order_acquire) != tail)
            return false;                                    // full
        slot.data = d;
        slot.seq.store(tail + 1, std::memory_order_release); // publish
        ++tail;
        return true;
    }

    bool pop(T& out)                                         // any consumer thread
    {
        std::size_t h = head.load(std::memory_order_relaxed);
        for (;;)
        {
            Slot& slot = arr[h & mask];
            std::size_t s = slot.seq.load(std::memory_order_acquire);
            std::intptr_t diff = (std::intptr_t)s - (std::intptr_t)(h + 1);

            if (diff == 0)                                   // filled for position h
            {
                if (head.compare_exchange_weak(h, h + 1, std::memory_order_relaxed))
                {
                    out = std::move(slot.data);
                    slot.seq.store(h + N, std::memory_order_release);  // free slot
                    return true;
                }
            }
            else if (diff < 0)
                return false;                                // empty
            else
                h = head.load(std::memory_order_relaxed);
        }
    }

private:
    struct Slot
    {
        std::atomic<std::size_t> seq;
        T data{};
    };

    static constexpr std::size_t mask = N - 1;

    Slot arr[N];
    alignas(64) std::size_t tail = 0;              // producer only
    alignas(64) std::atomic<std::size_t> head{0};  // consumers
};

int main()
{
    constexpr int C = 4, TOTAL = 400000;
    SpmcRing<int, 8> q;
    std::atomic<long long> sum{0};
    std::atomic<int> count{0};
    std::vector<std::thread> consumers;

    for (int c = 0; c < C; ++c)
        consumers.emplace_back([&] {
            int v;
            while (count.load() < TOTAL)
                if (q.pop(v)) { sum += v; ++count; }
                else std::this_thread::yield();
        });

    for (int i = 1; i <= TOTAL; ++i)                         // single producer
        while (!q.push(i)) std::this_thread::yield();

    for (auto& t : consumers) t.join();
    bool ok = count == TOTAL && sum == (long long)TOTAL * (TOTAL + 1) / 2;
    std::cout << (ok ? "OK" : "FAIL") << '\n';
}
