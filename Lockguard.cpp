#include <iostream>
#include <unordered_map>
#include <string>

template<typename T>
using myMap = std::unordered_map<std::string, T>;

myMap<in> ages;

template<typename M>
class LockGuard
{
    M &mtx;
    
    public:
    LockGuard(M &m): mtx(m)
    {
        mtx.lock();
    }
    
    ~LockGuard()
    {
        mtx.unlock();
    }
    
    LockGuard(const LockGuard& l) = delete;
    
    LockGuard& operator=(const LockGuard& l) = delete;
    
    static void* operator new(std::size_t) = delete;
    static void* operator new[](std::size_t) = delete;
    
};

int main()
{
    

    return 0;
}
