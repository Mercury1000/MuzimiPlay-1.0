#include "svc_worker.h"

namespace svc_transcode {
SvcWorker::SvcWorker(size_t thread_count) : _thread_count(thread_count) {
    for (size_t i = 0; i < thread_count; ++i) {
        _threads.push_back(std::thread(&SvcWorker::threadEntry, this));
    }
    _is_stop = false;
}
SvcWorker::~SvcWorker() {
    for (auto &thread : _threads) {
        thread.join();
    }
}
void SvcWorker::stop() {
    // 加锁
    std::unique_lock<std::mutex> lock(_mutex);
    _is_stop = true;
    _cv.notify_all();
}
void SvcWorker::addTask(Task &&task) {
    // 加锁
    std::unique_lock<std::mutex> lock(_mutex);
    _tasks.push(std::move(task));
    _cv.notify_one();
}

void SvcWorker::threadEntry() {
    while (!_is_stop) {
        Task task;
        { // 加锁
            std::unique_lock<std::mutex> lock(_mutex);
            // 等待任务
            _cv.wait(lock, [this]() { return !_is_stop || !_tasks.empty(); });
            // 有任务，执行
            if (!_tasks.empty()) {
                task = std::move(_tasks.front());
                _tasks.pop();
            }
        }
        if (task) task();
    }
}

} // namespace svc_transcode
