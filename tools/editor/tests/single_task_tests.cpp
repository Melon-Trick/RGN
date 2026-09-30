#include <atomic>
#include <chrono>
#include <exception>
#include <future>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

#include <bts_editor/framework/tasks/single_task.h>

#include "assertions.h"

namespace {
using bts_editor::tasks::SingleTask;
using editor_tests::require;
template <class T>
T consume(SingleTask<T>& task) {
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    do {
        if (auto value = task.poll())
            return std::move(*value);
        std::this_thread::yield();
    } while (std::chrono::steady_clock::now() < until);
    throw std::runtime_error("task did not finish");
}
void lifecycle() {
    SingleTask<std::unique_ptr<int>> task;
    require(!task.active() && !task.poll(), "initial task is empty");
    std::promise<void> release;
    auto gate = release.get_future();
    require(task.start([gate = std::move(gate)](const auto&) mutable {
        gate.get();
        return std::make_unique<int>(42);
    }),
            "move-only work admitted");
    require(task.active() && !task.poll(), "pending task poll does not wait");
    require(!task.start([](const auto&) -> std::unique_ptr<int> {
        throw std::runtime_error("refused work must not run");
    }),
            "overlap refused");
    release.set_value();
    require(*consume(task) == 42 && !task.active(), "owned result consumed once");
    require(!task.poll(), "no double publication");
    require(task.start([](const auto&) -> std::unique_ptr<int> {
        throw std::runtime_error("worker failure");
    }),
            "next task accepted");
    bool failed = false;
    try {
        static_cast<void>(consume(task));
    } catch (const std::runtime_error& error) {
        failed = std::string(error.what()) == "worker failure";
    }
    require(failed && !task.active(), "exception consumed and admission reusable");
    require(task.start([](const auto& signal) {
        require(!signal->load(), "fresh cancellation signal after earlier work");
        return std::make_unique<int>(7);
    }),
            "recovery accepted");
    require(*consume(task) == 7, "recovered result");
}
void joinedCancellation() {
    std::atomic_bool completed{};
    std::promise<void> started;
    auto ready = started.get_future();
    {
        SingleTask<int> task;
        task.start([&](const auto& signal) {
            started.set_value();
            while (!signal->load(std::memory_order_relaxed))
                std::this_thread::yield();
            completed.store(true);
            return 0;
        });
        ready.get();
    }
    require(completed.load(), "destructor cancels and joins before returning");
}
} // namespace
int main() {
    try {
        lifecycle();
        joinedCancellation();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
