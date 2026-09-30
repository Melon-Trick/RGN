#pragma once
#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <optional>
#include <utility>

namespace bts_editor::tasks {
/// Owner-thread admission/poll; only the shared cancellation signal crosses threads.
/// One task remains active until consumed, even if ready. Destruction requests
/// cancellation then joins. Work must poll cooperatively; no forced interruption.
template <class Result>
class SingleTask {
public:
    using Cancellation = std::shared_ptr<const std::atomic_bool>;
    SingleTask() = default;
    SingleTask(const SingleTask&) = delete;
    SingleTask& operator=(const SingleTask&) = delete;
    SingleTask(SingleTask&&) = delete;
    SingleTask& operator=(SingleTask&&) = delete;
    ~SingleTask() {
        cancel();
    }
    [[nodiscard]] bool active() const noexcept {
        return pending_.valid();
    }
    void cancel() noexcept {
        if (cancellation_)
            cancellation_->store(true, std::memory_order_relaxed);
    }
    /// Work owns its captures and returns Result(Cancellation). Launch exceptions
    /// propagate, leaving no active task. Refused admission never invokes Work.
    template <class Work>
    bool start(Work work) {
        if (active())
            return false;
        auto cancellation = std::make_shared<std::atomic_bool>();
        auto pending =
            std::async(std::launch::async,
                       [work = std::move(work), signal = Cancellation(cancellation)]() mutable {
                           return work(signal);
                       });
        cancellation_ = std::move(cancellation);
        pending_ = std::move(pending);
        return true;
    }
    /// Exceptions are rethrown once on consumption, just like std::future::get.
    std::optional<Result> poll() {
        if (!active() || pending_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return {};
        return pending_.get();
    }

private:
    std::shared_ptr<std::atomic_bool> cancellation_;
    std::future<Result> pending_; // joins before cancellation owner is destroyed
};
} // namespace bts_editor::tasks
