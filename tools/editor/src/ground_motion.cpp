#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_constraint_execution.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>

#include <rgn_editor/body_audit.h>
#include <rgn_editor/ground_motion.h>
#include <rgn_editor/actors/definition.h>

namespace rgn_editor {
using namespace rgn;
namespace {
class BodySupport final : public TrajectoryConstraint, public ConcurrentTrajectoryQueries {
public:
    BodySupport(std::shared_ptr<const TrajectoryConstraint> support,
                const ActorDefinition& actor,
                std::shared_ptr<const BodyAudit> terrain)
        : support_(std::move(support)), terrain_(std::move(terrain)) {
        actor_.body = actor.body;
        actor_.profile = actor.profile;
    }
    bool concurrentTrajectoryQueries() const noexcept override {
        const auto* capability =
            dynamic_cast<const ConcurrentTrajectoryQueries*>(support_.get());
        return capability && capability->concurrentTrajectoryQueries() && terrain_
               && terrain_->concurrentQueries();
    }
    TrajectoryConstraintStamp stamp() const override {
        auto value = support_->stamp();
        value.revision ^=
            (static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(actor_.profile.radius)) << 32U)
            ^ std::bit_cast<std::uint32_t>(actor_.profile.height)
            ^ std::rotl(static_cast<std::uint64_t>(actor_.body) + 1, 17);
        return value;
    }
    bool contains(Vec3 point) const override {
        return permitsSegment(point, point, 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        if (!support_->permitsSegment(from, to, radius))
            return false;
        auto envelope = actor_;
        envelope.profile.radius += radius;
        envelope.profile.height += 2 * radius;
        const Vec3 offset{0, 0, radius};
        return !terrain_->terrain(envelope, from - offset, to - offset);
    }
    float preferredRoom(Vec3 point, float radius, float horizon) const override {
        // The baked walkable footprint scores lateral room. Expanding the physical capsule
        // downward into its supporting floor would assign zero comfort everywhere.
        return support_->preferredRoom(point, radius, horizon);
    }

private:
    std::shared_ptr<const TrajectoryConstraint> support_;
    ActorDefinition actor_;
    std::shared_ptr<const BodyAudit> terrain_;
};
} // namespace
std::shared_ptr<const TrajectoryConstraint>
makeGroundBodySupport(const MotionPlan& navigation,
                      const ActorDefinition& actor,
                      const std::shared_ptr<const BodyAudit>& terrain) {
    if (!navigation.constraint() || !terrain)
        return {};
    return std::make_shared<BodySupport>(
        motion_detail::MotionPlanSupportAccess::retain(navigation), actor, terrain);
}
MotionPlan prepareGroundMotion(const Path& source,
                               const ActorDefinition& actor,
                               float navigationRadius,
                               float maximumStep,
                               const std::shared_ptr<const BodyAudit>& terrain,
                               const MotionPlanSettings& settings) {
    if (!std::isfinite(maximumStep) || maximumStep < 0 || !settings.valid())
        return {};
    auto physicalSettings = settings;
    physicalSettings.maximumSurfaceDeviation =
        std::max(settings.maximumSurfaceDeviation, maximumStep);
    auto base =
        MotionPlan::buildGround(source, navigationRadius, actor.profile.height, physicalSettings);
    if (!base.constraint() || !terrain)
        return base;
    const auto* navigation = base.constraint();
    auto constraint = makeGroundBodySupport(base, actor, terrain);
    // The composed oracle now owns its navigation snapshot independently. Retire
    // P+C bytes of base source/curve before corrected fitting, instead of pinning
    // them for the returned plan's lifetime. O(1) facade reset; O(P+C) destruction
    // and allocator costs are separate, and the initial fit itself is unchanged.
    base = {};
    auto path = source;
    float raster = std::numeric_limits<float>::infinity();
    for (const auto& span : path.topology)
        raster = std::min(raster, span.geometry.snapshot->bakedVerticalResolution);
    const float band = physicalSettings.maximumSurfaceDeviation + raster;
    for (auto& point : path.points) {
        const auto original = point.position;
        for (int iteration = 0; iteration < 32; ++iteration) {
            const auto hit = terrain->terrain(actor, point.position, point.position);
            if (!hit)
                break;
            const auto candidate =
                point.position + hit->normal * (hit->penetration + BodyAudit::penetrationTolerance);
            if (distance(candidate, original) > band + actor.profile.radius
                || !navigation->permitsSegment(candidate, candidate, 0)) {
                return {};
            }
            point.position = candidate;
        }
    }
    // Retain corridor topology. The vertical band accounts for the host's
    // configured step capability; every corrected chord also sweeps the real body.
    for (int pass = 0; pass < 8; ++pass) {
        bool changed = false;
        for (std::size_t i = 1; i < path.points.size(); ++i) {
            auto& a = path.points[i - 1].position;
            auto& b = path.points[i].position;
            if (constraint->permitsSegment(a, b, 0))
                continue;
            const float availableA = std::max(0.F, source.points[i - 1].position.z + band - a.z);
            const float availableB = std::max(0.F, source.points[i].position.z + band - b.z);
            bool repaired = false;
            for (int sample = 1; sample <= 32; ++sample) {
                const float fraction = static_cast<float>(sample) / 32;
                const Vec3 offsetA{0, 0, availableA * fraction},
                    offsetB{0, 0, availableB * fraction};
                if (constraint->permitsSegment(a + offsetA, b + offsetB, 0)) {
                    a += offsetA;
                    b += offsetB;
                    repaired = changed = true;
                    break;
                }
            }
            if (!repaired) {
                const auto contact = terrain->terrain(actor, a, b);
                if (contact) {
                    for (int sample = 1; sample <= 32; ++sample) {
                        const auto offset =
                            contact->normal
                            * (actor.profile.radius * static_cast<float>(sample) / 32);
                        if (distance(a + offset, source.points[i - 1].position)
                                > band + actor.profile.radius
                            || distance(b + offset, source.points[i].position)
                                   > band + actor.profile.radius)
                            continue;
                        if (constraint->permitsSegment(a + offset, b + offset, 0)) {
                            a += offset;
                            b += offset;
                            repaired = changed = true;
                            break;
                        }
                    }
                }
            }
            if (!repaired)
                return {};
        }
        if (!changed)
            break;
    }
    path.length = 0;
    for (std::size_t i = 0; i < path.points.size(); ++i) {
        const auto next = std::min(i + 1, path.points.size() - 1);
        const auto previous = i == 0 ? 0 : i - 1;
        path.points[i].direction =
            (path.points[next].position - path.points[previous].position).normalized();
        if (i > 0) {
            if (!constraint->permitsSegment(
                    path.points[i - 1].position, path.points[i].position, 0))
                return {};
            path.length += distance(path.points[i - 1].position, path.points[i].position);
        }
    }
    return MotionPlan::buildConstrained(std::move(path), std::move(constraint), 0, settings);
}
} // namespace rgn_editor
