#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <iostream>
#include <thread>
#include <vector>

// Multiple producers, ONE consumer.
template <typename T, std::size_t N>
class MpscRing
{
    static_assert(N >= 2 && (N & (N - 1)) == 0, "N must be a power of two >= 2");

public:
    MpscRing()
    {
        for (std::size_t i = 0; i < capacity; ++i)
            arr[i].seq.store(i, std::memory_order_relaxed);  // slot i is free for position i
    }

    bool push(const T& d)
    {
        std::size_t t = tail.load(std::memory_order_relaxed);
        for (;;)
        {
            Slot& slot = arr[t & mask];
            std::size_t s = slot.seq.load(std::memory_order_acquire);
            std::intptr_t diff = (std::intptr_t)s - (std::intptr_t)t;

            if (diff == 0)                                   // slot free for position t
            {
                if (tail.compare_exchange_weak(t, t + 1, std::memory_order_relaxed))
                {
                    slot.data = d;                           // write the data
                    slot.seq.store(t + 1, std::memory_order_release);  // publish
                    return true;
                }
                // CAS failed: t was refreshed automatically, loop again
            }
            else if (diff < 0)                               // s < t: consumer hasn't freed it, full
                return false;
            else                                             // another producer moved ahead
                t = tail.load(std::memory_order_relaxed);
        }
    }

    bool pop(T& out)
    {
        Slot& slot = arr[head & mask];
        if (slot.seq.load(std::memory_order_acquire) != head + 1)
            return false;                                    // nothing published yet
        out = std::move(slot.data);
        slot.seq.store(head + capacity, std::memory_order_release);  // free for the next lap
        ++head;
        return true;
    }

private:
    struct Slot
    {
        std::atomic<std::size_t> seq;
        T data{};
    };

    static constexpr std::size_t capacity = N;
    static constexpr std::size_t mask = N - 1;

    Slot arr[N];
    alignas(64) std::atomic<std::size_t> tail{0};  // shared by producers
    alignas(64) std::size_t head = 0;              // consumer only
};

int main()
{
    MpscRing<int, 8> q;
    std::vector<std::thread> producers;
    for (int p = 0; p < 4; ++p)
        producers.emplace_back([&] {
            for (int i = 1; i <= 100000; ++i)
                while (!q.push(i)) std::this_thread::yield();   // retry while full
        });

    long long sum = 0;
    int v;
    for (int n = 0; n < 400000;)                                // single consumer
        if (q.pop(v)) { sum += v; ++n; }
        else std::this_thread::yield();

    for (auto& t : producers) t.join();
    std::cout << (sum == 4LL * 100000 * 100001 / 2 ? "OK" : "FAIL") << '\n';
}
