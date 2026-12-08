#include <iostream>
#include <vector>

template <typename T>
class MyUniquePtr
{
    T *ptr;
    public:
    MyUniquePtr(T* p): ptr(p){}
    
    MyUniquePtr(const MyUniquePtr&) = delete;
    MyUniquePtr& operator=(const MyUniquePtr&) = delete;
    
    MyUniquePtr(MyUniquePtr&& p) noexcept
    {
        ptr = std::move(p.ptr);
        p.ptr = nullptr;
    }
    
    MyUniquePtr& operator=(MyUniquePtr&& p) noexcept
    {
        if(this != &p)
        {
            delete ptr;
            ptr = std::move(p.ptr);
            p.ptr = nullptr;
        }
        
        return *this;
    }
    
    ~MyUniquePtr()
    {
        delete ptr;
    }
};

int main()
{
    MyUniquePtr<int> p = new int(5);
    MyUniquePtr<int> q = std::move(p);
    MyUniquePtr<int> s = new int(1);
    s = std::move(p);

    return 0;
}
