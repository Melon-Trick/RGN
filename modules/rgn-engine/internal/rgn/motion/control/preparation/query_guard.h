#pragma once
#include <rgn/motion/control/movement_preparation.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <limits>
#include <memory>
#include <utility>

namespace rgn::preparation_detail {
struct QueryRefusal {
    TrajectorySegmentStatus reason;
};
/// Synchronous observation of the REAL private controller queries. No second
/// geometric pass guesses why a controller refused. The source stays retained,
/// cancellation/deadline/stamp are checked around foreign code, and no callback
/// effect/credit is refunded. O(1) local state; source work and allocation separate.
class QueryGuard final : public TrajectoryConstraint {
public:
    QueryGuard(std::shared_ptr<const TrajectoryConstraint> source,
               TrajectoryConstraintStamp expected,
               const QueryControl& control,
               MovementPreparationDiagnostics& diagnostics)
        : source_(std::move(source)), expected_(expected), control_(control),
          diagnostics_(diagnostics) {}
    void check() const {
        const auto status = query_detail::interruptionStatus(control_);
        if (status == PathStatus::cancelled)
            throw QueryRefusal{TrajectorySegmentStatus::cancelled};
        if (status == PathStatus::timedOut)
            throw QueryRefusal{TrajectorySegmentStatus::timedOut};
        if (source_->stamp() != expected_)
            throw QueryRefusal{TrajectorySegmentStatus::staleSource};
    }
    [[nodiscard]] bool unknownRefusal() const noexcept {
        return unknown_;
    }
    [[nodiscard]] TrajectoryConstraintStamp stamp() const override {
        check();
        return expected_;
    }
    [[nodiscard]] bool contains(Vec3 point) const override {
        check();
        const bool permitted = source_->contains(point);
        check();
        unknown_ = unknown_ || !permitted;
        return permitted;
    }
    [[nodiscard]] bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        check();
        if (diagnostics_.segmentQueries == std::numeric_limits<std::size_t>::max())
            throw QueryRefusal{TrajectorySegmentStatus::budgetExceeded};
        ++diagnostics_.segmentQueries;
        const auto result = classifyTrajectorySegment(*source_, from, to, radius);
        check();
        if (result == TrajectorySegmentStatus::permitted)
            return true;
        if (result == TrajectorySegmentStatus::rejected)
            return false;
        if (result == TrajectorySegmentStatus::unclassifiedRefusal) {
            unknown_ = true;
            return false;
        }
        throw QueryRefusal{result};
    }
    [[nodiscard]] float preferredRoom(Vec3 point, float radius, float horizon) const override {
        check();
        const float room = source_->preferredRoom(point, radius, horizon);
        check();
        return room;
    }

private:
    std::shared_ptr<const TrajectoryConstraint> source_;
    TrajectoryConstraintStamp expected_;
    const QueryControl& control_;
    MovementPreparationDiagnostics& diagnostics_;
    mutable bool unknown_{};
};
} // namespace rgn::preparation_detail
