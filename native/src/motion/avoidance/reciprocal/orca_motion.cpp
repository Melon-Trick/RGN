// SPDX-FileCopyrightText: 2008 University of North Carolina at Chapel Hill
// SPDX-License-Identifier: Apache-2.0
// Shared extraction of the historical ORCA plane construction.
#include <beyond_the_stars/motion/avoidance/reciprocal/physical_modes.h>

#include <cmath>
#include <limits>
#include <plane.h>
#include <vector3.h>
namespace beyond_the_stars::avoidance_detail {
Plane orcaMotionPlane(const ReciprocalPair& pair){
    const auto& relativePosition=pair.relativePosition;
    const auto& relativeVelocity=pair.relativeVelocity;
    const float invTimeHorizon=1.F/pair.timeHorizon,distSq=absSq(relativePosition);
    const float combinedRadius=pair.combinedRadius,combinedRadiusSq=combinedRadius*combinedRadius;
    Plane plane;
    Vector3 u;

    if (distSq > combinedRadiusSq) {
      /* No collision. */
      const Vector3 w = relativeVelocity - invTimeHorizon * relativePosition;
      /* Vector from cutoff center to relative velocity. */
      const float wLengthSq = absSq(w);

      const float dotProduct = w * relativePosition;

      if (dotProduct < 0.0F &&
          dotProduct * dotProduct > combinedRadiusSq * wLengthSq) {
        /* Project on cut-off circle. */
        const float wLength = std::sqrt(wLengthSq);
        const Vector3 unitW = w / wLength;

        plane.normal = unitW;
        u = (combinedRadius * invTimeHorizon - wLength) * unitW;
      } else {
        /* Project on cone. */
        const float a = distSq;
        const float b = relativePosition * relativeVelocity;
        const float c = absSq(relativeVelocity) -
                        absSq(cross(relativePosition, relativeVelocity)) /
                            (distSq - combinedRadiusSq);
        const float t = (b + std::sqrt(b * b - a * c)) / a;
        const Vector3 ww = relativeVelocity - t * relativePosition;
        const float wwLength = abs(ww);
        const Vector3 unitWW = ww / wwLength;

        plane.normal = unitWW;
        u = (combinedRadius * t - wwLength) * unitWW;
      }
    } else {
      /* Collision. */
      const float invTimeStep = 1.0F / pair.timeStep;
      const Vector3 w = relativeVelocity - invTimeStep * relativePosition;
      const float wLength = abs(w);
      const Vector3 unitW = w / wLength;

      plane.normal = unitW;
      u = (combinedRadius * invTimeStep - wLength) * unitW;
    }

    plane.point = pair.velocity + pair.responsibility * u;
    return plane;
}
Vector3 orcaIntentCorrection(const ReciprocalIntent& intent) {
    const auto reference = [](const Vector3& preferred, float speed) {
        const float square = absSq(preferred);
        if (square >= std::numeric_limits<float>::min() && std::isfinite(square))
            return normalize(preferred) * speed;
        // Preserve the usual arithmetic. Only widen when a finite heading's squared
        // magnitude overflowed or underflowed; preference magnitude is not a speed limit.
        const double length =
            std::hypot(double(preferred.x()), double(preferred.y()), double(preferred.z()));
        if (!(length > 0) || !std::isfinite(length))
            return Vector3{};
        return Vector3{static_cast<float>(double(preferred.x()) / length * double(speed)),
                       static_cast<float>(double(preferred.y()) / length * double(speed)),
                       static_cast<float>(double(preferred.z()) / length * double(speed))};
    };
    const auto relative = reference(intent.preferred, intent.maximumSpeed)
                          - reference(intent.otherPreferred, intent.otherMaximumSpeed);
    const float speedSq = absSq(relative);
    if (!(speedSq > 0.F) || !std::isfinite(speedSq))
        return {};
    const float approach = (intent.relativePosition * relative) / speedSq;
    const auto miss = intent.relativePosition - relative * approach;
    const bool upcoming = approach > intent.timeStep && approach < intent.timeHorizon;
    if (!upcoming || !(absSq(miss) < intent.combinedRadius * intent.combinedRadius))
        return {};
    // A common up direction gives opposite passing sides to opposing headings.
    // For unconstrained 3D motion choose a nonparallel axis deterministically.
    auto up = intent.planeNormal;
    if (absSq(up) < .5F)
        up = std::abs(intent.relativePosition.z()) < std::abs(intent.relativePosition.y())
                 ? Vector3{0, 0, 1} : Vector3{0, 1, 0};
    const auto tangent = cross(intent.relativePosition, up);
    const float tangentSq = absSq(tangent);
    if (!(tangentSq > 0.F) || !std::isfinite(tangentSq))
        return {};
    // Share the missing lateral separation equally over the predicted approach.
    const auto correction = normalize(tangent)
                            * ((intent.combinedRadius - abs(miss)) / (2.F * approach));
    return std::isfinite(correction.x()) && std::isfinite(correction.y())
                   && std::isfinite(correction.z())
               ? correction : Vector3{};
}
} // namespace beyond_the_stars::avoidance_detail
