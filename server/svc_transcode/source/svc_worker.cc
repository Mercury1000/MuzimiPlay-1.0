#include "svc_worker.h"
#include <microservice_scaffold/log.h>
#include <exception>

namespace svc_transcode {
SvcWorker::SvcWorker(size_t thread_count) : _is_stop(false), _thread_count(thread_count) {
    for (size_t i = 0; i < thread_count; ++i) {
        _threads.push_back(std::thread(&SvcWorker::threadEntry, this));
    }
}
SvcWorker::~SvcWorker() {
    stop();
    for (auto &thread : _threads) {
        if (thread.joinable()) thread.join();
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
        if (task) {
            try {
                task();
            } catch (const std::exception &e) {
                ERR("转码任务执行失败: {}", e.what());
            } catch (...) {
                ERR("转码任务执行失败: 未知异常");
            }
        }
    }
}

} // namespace svc_transcode
