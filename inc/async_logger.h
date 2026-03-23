#include <iostream>
#include <fstream>
#include <queue>
#include <thread>

class Async_Logger {
private:
    std::ostream& stream;
    std::queue<std::string> log_queue;
    std::mutex queue_guard;
    std::condition_variable cv;
    std::jthread worker;

public:
    Async_Logger(std::ostream& out = std::cout) : stream(out),
        worker([this](std::stop_token st){run(st);})
    {}

    ~Async_Logger() {
        cv.notify_all();
    }

    void post(std::string& str) {
        std::unique_lock<std::mutex> lockGuard(queue_guard);
        log_queue.push(std::move(str));
        cv.notify_one();
    }

    void run(std::stop_token token) {
        while (!token.stop_requested()) {
            std::string data;
            {
                std::unique_lock<std::mutex> lockGuard(queue_guard);
                cv.wait(lockGuard, [&]{ return !log_queue.empty(); });
                if (token.stop_requested()) break;
                data.swap(log_queue.front());
                log_queue.pop();
            }
            stream << data;
        }
    }
};