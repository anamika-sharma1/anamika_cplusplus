#include <iostream>

template <typename T>
class MySharePtr
{
    T *ptr;
    int *count;
    public:
    MySharePtr(T *p) : ptr(p), count(new int(1)){}

    MySharePtr(const MySharePtr& msp)
    {
        ptr = msp.ptr;
        count = msp.count;
        if (count) ++(*count);
    }

    MySharePtr& operator=(const MySharePtr&msp)
    {
        if(count && --(*count) == 0)
        {
            delete ptr;
            delete count;
        }
        ptr = msp.ptr;
        count = msp.count;
        if (count) ++(*count);
    }

    MySharePtr(MySharePtr&& msp) noexcept
    {
        ptr = std::move(msp.ptr);
        count = std::move(msp.count);
        ++(*count);
    }

    MySharePtr& operator=(MySharePtr&& msp) noexcept
    {
        ptr = std::move(msp.ptr);
        count = std::move(msp.count);
        msp.ptr = nullptr;
        msp.count = nullptr;
    }
    
    ~MySharePtr()
    {
        if(count && --(*count) == 0)
        {
            delete ptr;
            delete count;
        }
    }
};

int main()
{
    MySharePtr<int> m = new int(1);   
    return 0;
}
