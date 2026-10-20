#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

namespace rgn_editor::arrival_detail {
using StationaryBodies =
    rgn::foundation_detail::SharedBudgetVector<rgn::NavigationStationaryGroundBody>;
/// Retained oracle: immutable geometry, cumulative lifetime diagnostics.
/// Worker capability is forwarded only from a concurrent terrain oracle. Atomic credits
/// protect preparation credits without holding a lock over any terrain callback.
/// Proposal and fitting share one cumulative preparation quota. Execution is search-free:
/// each chord visits <= B retained bodies, bounded by the user's maximumAgents. It does
/// not expire a safe plan by spending preparation credits. Counters never reset.
/// Moving peers remain certified by native physical-intent admission.
class StationaryGuidanceSupport final : public rgn::TrajectoryConstraint,
                                        public rgn::ClassifiedTrajectoryQueries {
public:
    StationaryGuidanceSupport(std::shared_ptr<const rgn::TrajectoryConstraint>,
                              std::shared_ptr<const StationaryBodies>,
                              rgn::NavigationStationaryGroundBody mover,
                              float clearance,
                              std::size_t maximumChecks);
    /// Configure exactly once before proposing or querying; source controls are borrowed
    /// only until return, owned thereafter. finishProposal seals the initial serial work.
    [[nodiscard]] rgn::PathStatus configure(const rgn::QueryControl&,
                                            const rgn::QueryControl&,
                                            const std::shared_ptr<rgn::RetainedMemoryBudget>&);
    void finishProposal();
    /// Exactly once after preparation, before publication or worker capture.
    void beginExecution();
    [[nodiscard]] bool concurrentTrajectoryQueries() const noexcept override;
    [[nodiscard]] rgn::TrajectoryConstraintStamp stamp() const override;
    [[nodiscard]] bool contains(rgn::Vec3) const override;
    [[nodiscard]] bool permitsSegment(rgn::Vec3, rgn::Vec3, float) const override;
    [[nodiscard]] rgn::TrajectorySegmentStatus
    classifySegment(rgn::Vec3, rgn::Vec3, float) const override;
    [[nodiscard]] rgn::PathStatus status() const noexcept {
        return status_.load();
    }
    [[nodiscard]] const rgn::QueryControl& execution() const noexcept {
        return execution_;
    }
    [[nodiscard]] const rgn::TrajectoryConstraint& terrain() const noexcept {
        return *terrain_;
    }
    [[nodiscard]] rgn::NavigationStationaryGroundWork& proposalWork();
    /// Independent atomic observations, not a coherent cross-counter transaction.
    [[nodiscard]] rgn::NavigationStationaryGroundWork workSnapshot() const noexcept {
        return {broad_.load(), pairs_.load(), terrainQueries_.load()};
    }
    [[nodiscard]] std::size_t maximumChecks() const noexcept {
        return maximumChecks_;
    }
    [[nodiscard]] std::size_t preparationChecks() const noexcept {
        return executing_.load() ? preparationPairs_ : pairs_.load();
    }

private:
    template <class TerrainQuery>
    [[nodiscard]] rgn::TrajectorySegmentStatus
    evaluateSegment(rgn::Vec3, rgn::Vec3, float, const TerrainQuery&) const;
    [[nodiscard]] bool check() const;
    [[nodiscard]] bool increment(std::atomic_size_t&, std::size_t maximum) const;
    void refuse(rgn::PathStatus) const;
    std::shared_ptr<const rgn::TrajectoryConstraint> terrain_;
    std::shared_ptr<const StationaryBodies> bodies_;
    rgn::NavigationStationaryGroundBody mover_;
    float clearance_;
    std::size_t maximumChecks_;
    std::uint64_t geometryFingerprint_{};
    // Signal storage must be destroyed before its lease. The retained ledger state
    // survives the coordinator through the lease, control and shared allocators.
    std::optional<rgn::RetainedMemoryBudget::Reservation> signals_;
    rgn::QueryControl execution_;
    rgn::NavigationStationaryGroundWork work_;
    // C++20 default construction value-initializes each atomic's underlying scalar.
    std::atomic_bool sealed_;
    std::atomic_bool executing_;
    std::size_t preparationPairs_{};
    mutable std::atomic_size_t broad_, pairs_, terrainQueries_;
    mutable std::atomic<rgn::PathStatus> status_{rgn::PathStatus::success};
};
} // namespace rgn_editor::arrival_detail
