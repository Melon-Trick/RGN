#pragma once
#include <rgn/engine/navigation_engine.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
namespace rgn::ffi_detail {
inline bool validConstraint(const RgnTrajectoryConstraint* value) {
    return validStructure(value, offsetof(RgnTrajectoryConstraint, preferred_room))
           && (value->struct_size <= offsetof(RgnTrajectoryConstraint, classify_segment)
               || value->struct_size >= sizeof(RgnTrajectoryConstraint))
           && value->stamp && value->contains && value->permits_segment;
}
/// The adapter only translates borrowed ABI data. Certification/publication stay in Engine.
class HostTrajectoryConstraint : public TrajectoryConstraint {
public:
    explicit HostTrajectoryConstraint(const RgnTrajectoryConstraint& callbacks,
                                      std::shared_ptr<void> lifetime = {})
        : lifetime_(std::move(lifetime)) {
        callbacks_.user_data = callbacks.user_data;
        callbacks_.stamp = callbacks.stamp;
        callbacks_.contains = callbacks.contains;
        callbacks_.permits_segment = callbacks.permits_segment;
        if (hasField(&callbacks,
                     offsetof(RgnTrajectoryConstraint, preferred_room),
                     sizeof(callbacks.preferred_room)))
            callbacks_.preferred_room = callbacks.preferred_room;
    }
    TrajectoryConstraintStamp stamp() const override {
        RgnTrajectoryConstraintStamp result{};
        check(callbacks_.stamp(callbacks_.user_data, &result));
        return {NavDomain::fromValue(result.domain), result.source, result.revision};
    }
    bool contains(Vec3 point) const override {
        const auto value = convert(point);
        uint32_t allowed{};
        check(callbacks_.contains(callbacks_.user_data, &value, &allowed));
        return decision(allowed);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        const auto start = convert(from);
        const auto end = convert(to);
        uint32_t allowed{};
        check(callbacks_.permits_segment(callbacks_.user_data, &start, &end, radius, &allowed));
        return decision(allowed);
    }

    float preferredRoom(Vec3 point, float radius, float horizon) const override {
        if (!callbacks_.preferred_room)
            return TrajectoryConstraint::preferredRoom(point, radius, horizon);
        const auto value = convert(point);
        float result{};
        check(callbacks_.preferred_room(callbacks_.user_data, &value, radius, horizon, &result));
        if (!std::isfinite(result) || result < 0 || result > std::max(0.0F, horizon))
            throw std::runtime_error("host trajectory room score out of range");
        return result;
    }

protected:
    [[nodiscard]] void* context() const noexcept {
        return callbacks_.user_data;
    }

private:
    std::shared_ptr<void> lifetime_;
    // Admission consumes ABI headers once. Retain only the five callback ports,
    // not their redundant struct_size/version. O(1) copy/storage; no change to
    // callback count, ownership, allocation or reclamation semantics. The typed
    // extension is owned only by its opting-in adapter, never legacy instances.
    struct CallbackPorts {
        void* user_data{};
        decltype(RgnTrajectoryConstraint::stamp) stamp{};
        decltype(RgnTrajectoryConstraint::contains) contains{};
        decltype(RgnTrajectoryConstraint::permits_segment) permits_segment{};
        decltype(RgnTrajectoryConstraint::preferred_room) preferred_room{};
    } callbacks_;
    static void check(RgnNavigationStatus status) {
        if (status != RGN_NAVIGATION_SUCCESS)
            throw std::runtime_error("host trajectory collision callback failed");
    }
    static bool decision(uint32_t allowed) {
        if (allowed > 1)
            throw std::runtime_error(
                "host trajectory collision callback returned an invalid decision");
        return allowed != 0;
    }
};

/// Optional typed transport; legacy adapters keep their existing boolean calls.
class ClassifiedHostTrajectoryConstraint final : public HostTrajectoryConstraint,
                                                 public ClassifiedTrajectoryQueries {
public:
    ClassifiedHostTrajectoryConstraint(const RgnTrajectoryConstraint& callbacks,
                                       std::shared_ptr<void> lifetime)
        : HostTrajectoryConstraint(callbacks, std::move(lifetime)),
          classify_(callbacks.classify_segment) {}
    [[nodiscard]] bool concurrentTrajectoryQueries() const noexcept override {
        return false;
    }
    [[nodiscard]] TrajectorySegmentStatus
    classifySegment(Vec3 from, Vec3 to, float radius) const override {
        const auto start = convert(from), end = convert(to);
        // A successful callback must write a known identity. A missing write must
        // fail closed, never inherit the zero-valued PERMITTED identity.
        RgnTrajectorySegmentStatus result = std::numeric_limits<RgnTrajectorySegmentStatus>::max();
        if (classify_(context(), &start, &end, radius, &result) != RGN_NAVIGATION_SUCCESS)
            throw std::runtime_error("host classified trajectory callback failed");
        const auto status = static_cast<TrajectorySegmentStatus>(result);
        if (!validTrajectorySegmentStatus(status))
            throw std::runtime_error(
                "host classified trajectory callback returned an invalid identity");
        return status;
    }

private:
    decltype(RgnTrajectoryConstraint::classify_segment) classify_;
};
inline std::shared_ptr<TrajectoryConstraint>
makeHostTrajectoryConstraint(const RgnTrajectoryConstraint& callbacks,
                             std::shared_ptr<void> lifetime = {}) {
    if (hasField(&callbacks,
                 offsetof(RgnTrajectoryConstraint, classify_segment),
                 sizeof(callbacks.classify_segment))
        && callbacks.classify_segment)
        return std::make_shared<ClassifiedHostTrajectoryConstraint>(callbacks, std::move(lifetime));
    return std::make_shared<HostTrajectoryConstraint>(callbacks, std::move(lifetime));
}

} // namespace rgn::ffi_detail
