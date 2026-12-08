#include <iostream>
#include <mutex>
#include <thread>
#include <semaphore>
int a = 1;
std::mutex m;

std::counting_semaphore<3> s(3);

void fun1()
{
       s.acquire();
       ++a;
       s.release();
}

void work()
{
    {
        std::lock_guard<std::mutex> lock(m);
        if(a < 0) return;
    }
    {
        std::lock_guard<std::mutex> lock(m);
        a--;
    }
}

int main()
{
    std::thread t1(fun1), t2(fun1), t3(fun1);
    
    t1.join();
    t2.join();
    t3.join();

    std::cout<<a<<std::endl;
    return 0;
}
