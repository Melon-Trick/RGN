#pragma once

#include <beyond_the_stars/planning/core/query_options.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <memory>
#include <utility>

namespace beyond_the_stars::query_detail {
/// One synchronous execution with cooperative cancellation from another thread.
/// Other operations and destruction must be serialized by the owner.
class OneShotQuery final {
public:
    OneShotQuery() = default;
    ~OneShotQuery() = default;
    OneShotQuery(const OneShotQuery&) = delete;
    OneShotQuery& operator=(const OneShotQuery&) = delete;
    OneShotQuery(OneShotQuery&&) = delete;
    OneShotQuery& operator=(OneShotQuery&&) = delete;
    [[nodiscard]] bool started() const noexcept {
        return started_;
    }
    [[nodiscard]] bool completed() const noexcept {
        return completed_;
    }
    void cancel() noexcept {
        cancelled_->store(true, std::memory_order_relaxed);
    }

    template <typename Operation>
    bool execute(double timeoutSeconds, Operation&& operation) {
        if (started_ || !std::isfinite(timeoutSeconds) || timeoutSeconds < 0)
            return false;
        QueryControl control;
        control.cancellationFlag = cancelled_;
        if (timeoutSeconds > 0) {
            const auto now = std::chrono::steady_clock::now();
            const auto available =
                std::chrono::duration<double>(std::chrono::steady_clock::time_point::max() - now)
                    .count();
            if (timeoutSeconds >= available)
                return false;
            control.deadline = now
                               + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                                   std::chrono::duration<double>(timeoutSeconds));
        }
        started_ = true;
        std::forward<Operation>(operation)(control);
        completed_ = true;
        return true;
    }

private:
    std::shared_ptr<std::atomic_bool> cancelled_{std::make_shared<std::atomic_bool>(false)};
    bool started_{}, completed_{};
};
} // namespace beyond_the_stars::query_detail
