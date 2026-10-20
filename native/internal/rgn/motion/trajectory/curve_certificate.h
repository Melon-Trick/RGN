#pragma once
#include <rgn/motion/trajectory/navigation_trajectory_state.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/geometry/trajectory_segment_query.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace rgn::trajectory_detail {
// Borrowed, synchronous interval-certification contract. The caller validates
// settings, retains the oracle/allocator and guards the source stamp before
// publication. Output is private scratch; failures never publish its prefix.
// Both stages use the same hull/swept-body kernel. Any nongeometric refusal
// permanently revokes the caller's additional geometric-certification stage.
class CurveIntervalCertificate final {
    using Output = foundation_detail::SharedBudgetVector<std::pair<float, Vec3>>;

public:
    CurveIntervalCertificate(const NavigationTrajectorySettings& settings,
                             const TrajectoryConstraint& constraint,
                             Output& output,
                             bool refine,
                             bool& geometricRefusalsOnly)
        : settings_(settings), constraint_(constraint), output_(output), refine_(refine),
          geometricRefusalsOnly_(geometricRefusalsOnly) {}
    NavigationTrajectoryBuildStatus validate(const CurveSegment& segment) {
        if (refine_ && !geometricRefusalsOnly_)
            return NavigationTrajectoryBuildStatus::noCollisionFreeCurve;
        output_.clear();
        output_.emplace_back(0.0F, segment.start);
        return appendFlattened(segment, 0.0F, segment.start, 1.0F, segment.end);
    }

private:
    static float pointSegmentDistance(Vec3 point, Vec3 start, Vec3 end) noexcept {
        const Vec3 edge = end - start;
        const float lengthSquared = edge.lengthSquared();
        if (lengthSquared <= trajectoryEpsilon)
            return distance(point, start);
        const float t = std::clamp(dot(point - start, edge) / lengthSquared, 0.0F, 1.0F);
        return distance(point, start + edge * t);
    }

    NavigationTrajectoryBuildStatus
    appendFlattened(const CurveSegment& segment, float t0, Vec3 p0, float t1, Vec3 p1) {
        if (output_.size() >= settings_.maximumSamples)
            return NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
        const float middleT = (t0 + t1) * 0.5F;
        const Vec3 middle = evaluate(segment, middleT);
        // Restricted cubic Bezier controls bound the entire curve by their convex hull. Testing
        // only its midpoint misses S-curves whose opposite excursions cancel at t=0.5.
        const float tangentInterval = (t1 - t0) / 3.0F;
        const Vec3 control0 = p0 + derivative(segment, t0) * tangentInterval;
        const Vec3 control1 = p1 - derivative(segment, t1) * tangentInterval;
        const float deviation = segment.linear ? 0.F
                                               : std::max(pointSegmentDistance(control0, p0, p1),
                                                          pointSegmentDistance(control1, p0, p1));
        const bool flatEnough = deviation <= settings_.maximumCurveDeviation
                                && distance(p0, p1) <= settings_.maximumChordLength;
        if (flatEnough) {
            // A capsule is convex: containing the restricted Bezier controls contains the complete
            // cubic, including opposite S-curve excursions. Use this local hull bound, not the
            // configured worst case. Preserve body clearance and round positive inflation outward.
            const float radius = deviation > 0
                                     ? std::nextafter(settings_.agentRadius + deviation,
                                                      std::numeric_limits<float>::infinity())
                                     : settings_.agentRadius;
            if (!std::isfinite(radius)) {
                geometricRefusalsOnly_ = false;
                return NavigationTrajectoryBuildStatus::noCollisionFreeCurve;
            }
            const auto query = [&](Vec3 from, Vec3 to, float clearance) {
                const auto status = classifyTrajectorySegment(constraint_, from, to, clearance);
                if (status != TrajectorySegmentStatus::permitted
                    && status != TrajectorySegmentStatus::rejected)
                    geometricRefusalsOnly_ = false;
                return status;
            };
            const auto certificate = query(p0, p1, radius);
            if (certificate == TrajectorySegmentStatus::permitted) {
                output_.emplace_back(t1, p1);
                return NavigationTrajectoryBuildStatus::success;
            }
            // A rejected majorant is not a collision witness for its enclosed curve.
            // Tighten this SAME cubic only in the final certification stage. Only a classified
            // geometric refusal authorizes the added work; legacy/unknown and execution
            // or resource refusals retain their conservative exit. Linear chords need
            // no tighter curve bound. A rejected physical midpoint also ends refinement;
            // a permitted midpoint alone NEVER certifies the intervening curve.
            // For S available output_ slots and P representable parameter bisections,
            // this depth-first traversal visits O(S+P) nodes: accepted leaves consume
            // slots and the first failing branch stops its ancestors. Stack is O(P),
            // output_ O(S), within the same sample quota/ledger; no cache is retained.
            // Oracle/classification, allocation and reclamation costs are separate.
            // More queries may be needed to certify an unchanged cubic; this is not a
            // claim of asymptotic acceleration. Evidence and physical-scope limits:
            // test/benchmarks/reports/curve-incumbent-certificate-20261020/README.md.
            // If this already-flat majorant cannot be split at a distinct parameter,
            // it remains uncertified, just as before this additional refinement.
            // This is still an uncertified majorant, not sample exhaustion. Coarse
            // repair precedes this optional stage; refinement cannot rearm it. The
            // separate quota and required-resolution guards stay unchanged.
            if (!refine_ || certificate != TrajectorySegmentStatus::rejected || segment.linear
                || middleT <= t0 || middleT >= t1
                || query(middle, middle, settings_.agentRadius)
                       != TrajectorySegmentStatus::permitted)
                return NavigationTrajectoryBuildStatus::noCollisionFreeCurve;
        }
        // There is no arbitrary depth at which precision silently degrades. Exhaustion of either
        // the caller's sample budget or representable parameter intervals is an explicit failure.
        if (middleT <= t0 || middleT >= t1)
            return NavigationTrajectoryBuildStatus::sampleBudgetExceeded;
        const auto first = appendFlattened(segment, t0, p0, middleT, middle);
        if (first != NavigationTrajectoryBuildStatus::success)
            return first;
        return appendFlattened(segment, middleT, middle, t1, p1);
    }

    const NavigationTrajectorySettings& settings_;
    const TrajectoryConstraint& constraint_;
    Output& output_;
    bool refine_;
    bool& geometricRefusalsOnly_;
};
} // namespace rgn::trajectory_detail
