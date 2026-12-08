#include <iostream>
#include <atomic>
#include <cassert>
#include <thread>

std::atomic<bool> x{false};
std::atomic<bool> y{false};
std::atomic<int> z = 0;

void storeOp()
{
    x.store(true, std::memory_order_relaxed);
    y.store(true, std::memory_order_relaxed);
}

void updateZ()
{
    while(!x.load());
    if(y.load())
    {
        z++;
    }
}

int main()
{
    std::thread t1(storeOp);
    std::thread t2(updateZ);
    
    t1.join();
    t2.join();
    
    assert(z != 0);

    return 0;
}
