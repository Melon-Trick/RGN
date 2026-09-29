#pragma once
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
namespace beyond_the_stars::ffi_detail {
inline bool validConstraint(const BtsTrajectoryConstraint* value) {
    return validStructure(value, offsetof(BtsTrajectoryConstraint, preferred_room)) && value->stamp
           && value->contains && value->permits_segment;
}
/// The adapter only translates borrowed ABI data. Certification/publication stay in Engine.
class HostTrajectoryConstraint final : public TrajectoryConstraint {
public:
    explicit HostTrajectoryConstraint(const BtsTrajectoryConstraint& callbacks,
                                      std::shared_ptr<void> lifetime = {})
        : lifetime_(std::move(lifetime)) {
        callbacks_.user_data = callbacks.user_data;
        callbacks_.stamp = callbacks.stamp;
        callbacks_.contains = callbacks.contains;
        callbacks_.permits_segment = callbacks.permits_segment;
        if (hasField(&callbacks,
                     offsetof(BtsTrajectoryConstraint, preferred_room),
                     sizeof(callbacks.preferred_room)))
            callbacks_.preferred_room = callbacks.preferred_room;
    }
    TrajectoryConstraintStamp stamp() const override {
        BtsTrajectoryConstraintStamp result{};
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

private:
    std::shared_ptr<void> lifetime_;
    BtsTrajectoryConstraint callbacks_ = BTS_TRAJECTORY_CONSTRAINT_INIT;
    static void check(BtsNavigationStatus status) {
        if (status != BTS_NAVIGATION_SUCCESS)
            throw std::runtime_error("host trajectory collision callback failed");
    }
    static bool decision(uint32_t allowed) {
        if (allowed > 1)
            throw std::runtime_error(
                "host trajectory collision callback returned an invalid decision");
        return allowed != 0;
    }
};

} // namespace beyond_the_stars::ffi_detail
