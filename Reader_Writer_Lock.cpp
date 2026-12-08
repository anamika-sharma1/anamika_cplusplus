#include <iostream>
#include <atomic>
#include <vector>
#include <thread>
#include <condition_variable>
#include <sstream>

class ReaderWriterLock
{
    std::mutex m;
    bool writing = false;
    int active_readers = 0;
    std::condition_variable cv;
    public:
    
    void readLock()
    {
        std::unique_lock<std::mutex> lk(m);
        cv.wait(lk, [this] {return !writing;});
        ++active_readers;
    }
    
    void readUnlock()
    {
        std::unique_lock<std::mutex> lk(m);
        if(--active_readers == 0)
          cv.notify_all();
    }
    
    void writeLock()
    {
        std::unique_lock<std::mutex> lk(m);
        cv.wait(lk, [this] {return !writing && active_readers == 0;});
        writing = true;
    }
    
    void writeUnlock()
    {
        std::unique_lock<std::mutex> lk(m);
        writing = false;
        cv.notify_all();
    }
    
}rwLock;

int balance = 0;

void reader(int i)
{
    rwLock.readLock();
    std::ostringstream ss;
    ss<<"Reading started: thread: "<<std::this_thread::get_id()<<" balance: "<<balance<<std::endl;
    std::cout<<ss.str();
    rwLock.readUnlock();
}

void writer(int i)
{
    rwLock.writeLock();
    std::cout<<"Writing started: thread: "<<i<<"balance: "<<++balance<<std::endl;
    rwLock.writeUnlock();
}

int main()
{
    std::vector<std::thread> vt;
    
    for(int i = 0; i < 4; ++i)
    {
        vt.emplace_back(reader, i);
    }
    
    for(int i = 4; i < 8; ++i)
    {
        vt.emplace_back(writer, i);
    }
    
    for(auto&t : vt) t.join();

    return 0;
}
