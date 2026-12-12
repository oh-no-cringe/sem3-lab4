#ifndef LR4_THREADS_H
#define LR4_THREADS_H

#include <condition_variable>
#include <exception>
#include <memory>
#include <mutex>
#include <thread>

template <class Work>
void run_threads(int count, Work work) {
    auto threads = std::make_unique<std::thread[]>(count);
    auto errors = std::make_unique<std::exception_ptr[]>(count);
    std::mutex mutex;
    std::condition_variable ready;
    bool start = false;
    bool cancel = false;
    int created = 0;

    try {
        for (; created < count; ++created) {
            threads[created] = std::thread([&, index = created] {
                {
                    std::unique_lock<std::mutex> lock(mutex);
                    ready.wait(lock, [&] { return start || cancel; });
                    if (cancel) {
                        return;
                    }
                }

                try {
                    work(index);
                } catch (...) {
                    errors[index] = std::current_exception();
                }
            });
        }
    } catch (...) {
        {
            std::lock_guard<std::mutex> lock(mutex);
            cancel = true;
        }
        ready.notify_all();
        for (int i = 0; i < created; ++i) {
            threads[i].join();
        }
        throw;
    }

    {
        std::lock_guard<std::mutex> lock(mutex);
        start = true;
    }
    ready.notify_all();

    for (int i = 0; i < count; ++i) {
        threads[i].join();
    }
    for (int i = 0; i < count; ++i) {
        if (errors[i]) {
            std::rethrow_exception(errors[i]);
        }
    }
}

#endif
