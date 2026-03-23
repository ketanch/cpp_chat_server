#include "thread_pool.h"

void Thread_Pool::run(std::stop_token token) {
    while (!token.stop_requested()) {
        std::packaged_task<void()> job;
        {
            std::unique_lock<std::mutex> lockGuard(queue_guard);
            cv.wait(lockGuard, [&]{ return !tasks.empty(); });
            if (token.stop_requested()) break;
            job.swap(tasks.front());
            tasks.pop();
        }
        job();
    }
}

Thread_Pool::Thread_Pool(int cnt = 1) {
    for (int i = 0; i < cnt; i++) {
        workers.emplace_back([this](std::stop_token st){
            run(st);
        });
    }
}

Thread_Pool::~Thread_Pool() {
    cv.notify_all();
}

void Thread_Pool::post(std::packaged_task<void()>& job) {
    std::unique_lock<std::mutex> lockGuard(queue_guard);
    tasks.push(std::move(job));
    cv.notify_one();
}