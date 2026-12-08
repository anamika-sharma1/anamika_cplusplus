#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <iostream>
#include <thread>
#include <vector>

// Multiple producers, multiple consumers.
template <typename T, std::size_t N>
class MpmcRing
{
    static_assert(N >= 2 && (N & (N - 1)) == 0, "N must be a power of two >= 2");

public:
    MpmcRing()
    {
        for (std::size_t i = 0; i < N; ++i)
            arr[i].seq.store(i, std::memory_order_relaxed);
    }

    bool push(const T& d)
    {
        std::size_t t = tail.load(std::memory_order_relaxed);
        for (;;)
        {
            Slot& slot = arr[t & mask];
            std::size_t s = slot.seq.load(std::memory_order_acquire);
            std::intptr_t diff = (std::intptr_t)s - (std::intptr_t)t;

            if (diff == 0)                                   // free for position t
            {
                if (tail.compare_exchange_weak(t, t + 1, std::memory_order_relaxed))
                {
                    slot.data = d;
                    slot.seq.store(t + 1, std::memory_order_release);  // publish
                    return true;
                }
            }
            else if (diff < 0)
                return false;                                // full
            else
                t = tail.load(std::memory_order_relaxed);
        }
    }

    bool pop(T& out)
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
                return false;                                // empty or not yet published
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
    alignas(64) std::atomic<std::size_t> tail{0};  // producers
    alignas(64) std::atomic<std::size_t> head{0};  // consumers
};

int main()
{
    constexpr int P = 4, C = 4, PER = 100000;
    MpmcRing<int, 8> q;
    std::atomic<long long> sum{0};
    std::atomic<int> count{0};
    std::vector<std::thread> threads;

    for (int p = 0; p < P; ++p)
        threads.emplace_back([&] {
            for (int i = 1; i <= PER; ++i)
                while (!q.push(i)) std::this_thread::yield();
        });

    for (int c = 0; c < C; ++c)
        threads.emplace_back([&] {
            int v;
            while (count.load() < P * PER)
                if (q.pop(v)) { sum += v; ++count; }
                else std::this_thread::yield();
        });

    for (auto& t : threads) t.join();
    bool ok = count == P * PER && sum == (long long)P * PER * (PER + 1) / 2;
    std::cout << (ok ? "OK" : "FAIL") << '\n';
}
