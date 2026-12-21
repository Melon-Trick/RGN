// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/frame.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/work_budget.h>

namespace rgn::navigation_detail {
// Stack-only. The query and its grant never move into the scheduler. Scheduling
// k indivisible calls costs O(k) clock reads, O(1) space and no heap allocation.
// Ordinary advance(n) has no meter and performs no clock reads.
class Frame {
    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::nanoseconds;

public:
    Frame(NavigationFrameLimits limits, const WorkBudget* grant, bool repairing)
        : grant_(grant), usage_(repairing ? report_.repair : report_.preparation),
          initial_(grant ? grant->used() : 0), start_(Clock::now()) {
        report_.limits = limits;
    }
    Frame(const Frame&) = delete;
    Frame& operator=(const Frame&) = delete;

    // A provider can consume a whole slice. Pass only the remainder to
    // the local solver, never a new duration or a second work grant.
    [[nodiscard]] NavigationFrameLimits remaining() const noexcept {
        const auto limits = report_.limits;
        const auto used = elapsed();
        return {limits.maximumSteps,
                used < limits.maximumElapsed ? limits.maximumElapsed - used : Duration::zero()};
    }

    [[nodiscard]] bool expired() const noexcept {
        return elapsed() >= report_.limits.maximumElapsed;
    }
    [[nodiscard]] bool startValidation() noexcept {
        const auto now = elapsed();
        if (now >= report_.limits.maximumElapsed)
            return false;
        validation_ = true;
        usage_.credits = grant_->used() - initial_;
        usage_.elapsed = now;
        return true;
    }

    template <class Pending, class Advance>
    NavigationFrameReport run(std::pmr::memory_resource& memory, Pending pending, Advance advance) {
        const auto limits = report_.limits;
        if (limits.maximumElapsed.count() < 0)
            report_.stop = NavigationFrameStop::invalidLimits;
        else {
            while (pending()) {
                if (report_.steps == limits.maximumSteps) {
                    report_.stop = NavigationFrameStop::stepLimit;
                    break;
                }
                if (expired()) {
                    report_.stop = NavigationFrameStop::timeLimit;
                    break;
                }
                ++report_.steps;
                advance();
            }
            if (!pending())
                report_.stop = NavigationFrameStop::settled;
        }
        return finish(memory, report_.stop);
    }

    // Include work around a nested plan (lookup and acquisition). All nested
    // preparation is already in the grant delta. Only validation is split
    // out, in O(1) time and storage, even after a late callback.
    NavigationFrameReport finish(std::pmr::memory_resource& memory,
                                 NavigationFrameStop stop,
                                 const NavigationFrameReport* plan = nullptr) noexcept {
        report_.stop = stop;
        if (plan) {
            report_.steps = plan->steps;
            report_.validationPending = plan->validationPending;
        }
        if (auto* quota = dynamic_cast<QuotaResource*>(&memory))
            report_.memory =
                NavigationFrameMemory{quota->limit(), quota->resident(), quota->peak()};
        report_.elapsed = elapsed();
        if (grant_) {
            report_.workLimit = grant_->limit();
            report_.workUsed = grant_->used();
            const auto used = report_.workUsed - initial_;
            if (validation_)
                report_.validation = {used - usage_.credits, report_.elapsed - usage_.elapsed};
            else {
                if (plan)
                    report_.validation = plan->validation;
                usage_ = {used - report_.validation.credits,
                          report_.elapsed - report_.validation.elapsed};
            }
        }
        return report_;
    }

private:
    Duration elapsed() const noexcept {
        return std::chrono::duration_cast<Duration>(Clock::now() - start_);
    }
    NavigationFrameReport report_{};
    const WorkBudget* grant_;
    NavigationStageUsage& usage_;
    std::uint64_t initial_;
    Clock::time_point start_;
    bool validation_{};
};
}
