// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstdint>

namespace rgn {
// Owner-thread cumulative credits. No reset/refund/copy. Failed reservations
// latch exhaustion; consumers must stop, even if a callback ignores the failure.
class WorkBudget {
public:
    explicit WorkBudget(std::uint64_t limit) noexcept : limit_(limit) {}
    WorkBudget(const WorkBudget&) = delete;
    WorkBudget& operator=(const WorkBudget&) = delete;
    [[nodiscard]] bool consume(std::uint64_t amount) noexcept {
        if (exhausted_ || amount > limit_ - used_) {
            exhausted_ = true;
            return false;
        }
        used_ += amount;
        return true;
    }
    [[nodiscard]] std::uint64_t used() const noexcept {
        return used_;
    }
    [[nodiscard]] std::uint64_t limit() const noexcept {
        return limit_;
    }
    [[nodiscard]] bool exhausted() const noexcept {
        return exhausted_;
    }

private:
    std::uint64_t limit_, used_{};
    bool exhausted_{};
};
} // namespace rgn
