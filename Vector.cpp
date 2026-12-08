#include <iostream>

template <typename T>
class MyVector
{
  std::size_t size = 0;
  std::size_t capacity = 0;
  T *data = nullptr;
  public:
  
  ~MyVector() {delete[] data;}
  
  void grow(std::size_t new_size)
  {
      T *new_data = new T[new_size];
      for(size_t i=0; i < size; i++)
      {
          new_data[i] = std::move(data[i]);
      }
      delete[] data;
      data = new_data;
      capacity = new_size;
  }
  
  void push_back(const T& t)
  {
      std::size_t new_size = 0;
      if(size == capacity)
      {
          new_size = size == 0 ? 1 : capacity * 2;
          grow(new_size);
      }
      data[size++] = t;
  }
  
  void pop_back()
  {
      --size;
  }
  
  T& operator[](int index)
  {
      return data[index];
  }
  
  std::size_t getSize()
  {
      return size;
  }
  
  T* begin()
  {
      return data;
  }
  
  T* end()
  {
      return data + size;
  }
};

int main()
{
    MyVector<int> v;
    v.push_back(1);
    v.push_back(2);
    
    std::cout<<v.getSize()<<std::endl;
    return 0;
}
