#include <atomic>
#include <vector>
#include <thread>
#include <future>
#include <queue>

class Thread_Pool {
private:
    std::vector<std::jthread> workers;
    std::queue<std::packaged_task<void()>> tasks;
    std::condition_variable cv;
    std::mutex queue_guard;

    void run(std::stop_token token);

public:
    Thread_Pool(int cnt);
    ~Thread_Pool();
    void post(std::packaged_task<void()>& job);
};