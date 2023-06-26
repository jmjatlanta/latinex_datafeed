#include <condition_variable>
#include <iostream>
#include <mutex>
#include <queue>

template<typename T>
class TSQueue {
    public:

    void push(T item)
    {
        std::unique_lock<std::mutex> lock(m);
        q.push(item);
        c.notify_one();
    }
    
    T pop()
    {
        std::unique_lock<std::mutex> lock(m);
        c.wait(lock, [this]() { return !q.empty(); });
        T item = q.front();
        q.pop();
        return item;
    }

    private:
    std::queue<T> q;
    std::mutex m;
    std::condition_variable c;
};