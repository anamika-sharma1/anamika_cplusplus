#include <bits/stdc++.h>

template<typename T>
class SPSCRingBuffer
{
    alignas(64) std::atomic<int> head{0};
    alignas(64) std::atomic<int> tail{0};
    int capacity = 10000;
    std::vector<T> buffer;
    
    public:
    SPSCRingBuffer(): buffer(capacity)
    {}
    
    bool push(const T& data)
    {
        int t = tail.load(std::memory_order_relaxed);
        int h = head.load(std::memory_order_acquire);
        
        if(t - h == capacity)
        {
            //full
            return false;
        }
        
        buffer[t % capacity] = data;
        tail.store(tail + 1, std::memory_order_release);
        return true;
    }
    
    T pop(bool &empty)
    {
        int t = tail.load(std::memory_order_acquire);
        int h = head.load(std::memory_order_relaxed);
        
        if(t == h)
        {
            //empty
            empty = true;
            return T();
        }
        
        T value = buffer[h % capacity];
        head.store(head + 1, std::memory_order_release);
        return value;
    }
};

SPSCRingBuffer<int> rb;

void producer()
{
    std::ostringstream ss;
    for(int i = 0; i<1000; i++)
    {
        rb.push(i);
        ss.str("");
        ss<<"Value pushed: "<<i<<std::endl;
        std::cout<<ss.str();
    }
}

void consumer()
{
    bool empty = false;
    std::ostringstream ss;
    int got = 0;
    while(got < 1000)
    {
        empty = false;
        ss.str("");
        int v = rb.pop(empty);
        if(!empty)
        {
            ss<<"Value popped: "<<v<<std::endl;
            std::cout<<ss.str();
            got++;
        }
    }
}

int main()
{
   std::thread t1(producer), t2(consumer);
    t1.join();
    t2.join();

    return 0;
}
