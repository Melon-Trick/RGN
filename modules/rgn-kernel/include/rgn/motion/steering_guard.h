// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/steering.h>

namespace rgn {
class QuotaResource;
namespace steering_detail {
struct GuardStorage;
}
struct SteeringGuardLimits {
    std::size_t maximumConditions, maximumNodes, maximumDepth, maximumBytes;
};
struct SteeringGuardStatistics {
    std::uint64_t work{};
    std::size_t nodes{}, conditions{}, residentBytes{}, peakBytes{}, quotaControlBytes{};
};
class SteeringGuardBuilder;
// Immutable program; copies share storage. Its upstream resource must outlive
// all copies. Views borrow this owner; a moved-from owner has an empty view.
class SteeringGuards {
public:
    [[nodiscard]] SteeringGuardProgram view() const& noexcept;
    SteeringGuardProgram view() const&& = delete;
    [[nodiscard]] std::size_t conditions() const noexcept;
    [[nodiscard]] SteeringGuardStatistics statistics() const noexcept;

private:
    friend class SteeringGuardBuilder;
    friend class SteeringProgramBuilder;
    explicit SteeringGuards(std::shared_ptr<const steering_detail::GuardStorage>);
    std::shared_ptr<const steering_detail::GuardStorage> data_;
};
struct SteeringGuardBuild {
    SteeringStatus status;
    std::optional<SteeringGuards> guards;
    SteeringGuardStatistics statistics;
};
// Serialized, single-publication construction of a preorder guard forest.
// Binary all/any, unary negate, explicit end per opened operator. Root order
// defines branch order; fallback remains the caller's explicit composition.
// All operations debit the supplied grant. Bytes include vector growth and
// the program/control block; the quota controller is reported separately.
// Upstream allocations/deallocations require the caller's synchronization.
class SteeringGuardBuilder {
public:
    SteeringGuardBuilder(SteeringGuardLimits, WorkBudget&, std::pmr::memory_resource&) noexcept;
    // Observe the sticky refusal while composing setup; no work/allocation.
    [[nodiscard]] SteeringStatus status() const noexcept {
        return status_;
    }
    SteeringGuardBuilder(const SteeringGuardBuilder&) = delete;
    SteeringGuardBuilder& operator=(const SteeringGuardBuilder&) = delete;
    SteeringGuardBuilder& all() noexcept;
    SteeringGuardBuilder& any() noexcept;
    SteeringGuardBuilder& negate() noexcept;
    SteeringGuardBuilder& test(SteeringCondition) noexcept;
    // Copy a complete preorder forest on an empty builder. Publication performs
    // the same full validation as fluent construction; no source view is retained.
    SteeringGuardBuilder& forest(std::span<const SteeringGuardNode>,
                                 std::size_t conditions) noexcept;
    SteeringGuardBuilder& end() noexcept;
    SteeringGuardBuild build() noexcept;

private:
    bool enter() noexcept;
    bool charge(std::size_t = 1) noexcept;
    void allocationFailure() noexcept;
    SteeringGuardBuilder& append(SteeringGuardKind, SteeringCondition = {}) noexcept;
    SteeringGuardStatistics statistics() const noexcept;
    SteeringGuardLimits limits_;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::shared_ptr<steering_detail::GuardStorage> data_;
    std::optional<std::size_t> parent_;
    std::size_t depth_{}, conditions_{};
    std::uint64_t used_{};
    SteeringStatus status_{SteeringStatus::ready};
    bool sealed_{}, busy_{};
};
} // namespace rgn
