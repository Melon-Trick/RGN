// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace rgn::studio::simulation {
inline void requirePhysics(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
// Development host physics queries, independent of any requested destination
// or retired movement program. The whole actual body sweep must be checked.
class ForceWorld : public MovementWorld {
public:
    virtual MovementBodyCheck validateActual(MovementBody, MovementTrajectory&, WorkContext&) = 0;
};
// Development-only box body, uniform gravity, horizontal center contact plane.
// No GUI, navigation policy, fixture defaults or file IO. The supplied resource
// and cooperative work budget own validation; subdivision never implies safety.
struct BoxBodyWorld : ForceWorld {
    BoxBodyWorld(MovementBody body,
                 SourceRevision source,
                 Vec3 gravity,
                 Vec3 half,
                 bool impulses,
                 double plane,
                 unsigned depth)
        : version(source), field(gravity), half(half), kicks(impulses), body(body), plane(plane),
          maximumSubdivision(depth) {}
    SourceRevision version;
    Vec3 field, half;
    bool kicks;
    MovementBody body;
    double plane;
    unsigned maximumSubdivision;
    std::vector<Aabb> obstacles;
    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return field;
    }
    MovementBodyCheck answer(MovementStatus status,
                             MovementRefusal reason = MovementRefusal::none) {
        return {status, reason, MovementCoverage::wholeMovement, version};
    }
    MovementBodyCheck
    validate(const MovementCandidate& c, MovementTrajectory& path, WorkContext& context) override {
        return validateBody(c, path, context);
    }
    MovementBodyCheck
    validateBody(const MovementCandidate& c, MovementTrajectory& path, WorkContext& context) {
        if (c.request().body.value != body.value || c.request().initial.hostState != 0
            || c.request().terminal.hostState != 0)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        if (!kicks
            && (c.program().initialVelocityChange != Vec3{}
                || c.program().terminalVelocityChange != Vec3{}))
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        const auto whole = path.bounds(0, path.duration());
        if (whole.status != MovementStatus::ready)
            return answer(whole.status);
        if (!whole.bounds)
            return answer(MovementStatus::invalidInput);
        if (c.program().contact == MovementContact::continuousSupport
            && (whole.bounds->minimum().y != plane || whole.bounds->maximum().y != plane))
            return answer(MovementStatus::refused, MovementRefusal::support);
        return validateGeometry(path, context);
    }
    MovementBodyCheck
    validateActual(MovementBody actual, MovementTrajectory& path, WorkContext& context) override {
        if (!context.work.consume(1))
            return answer(MovementStatus::workLimit);
        if (actual.value != body.value)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        if (!std::isfinite(path.duration()) || path.duration() < 0 || !half.finite() || half.x < 0
            || half.y < 0 || half.z < 0)
            return answer(MovementStatus::invalidInput);
        const auto whole = path.bounds(0, path.duration());
        if (whole.status != MovementStatus::ready)
            return answer(whole.status);
        if (!whole.bounds)
            return answer(MovementStatus::invalidInput);
        return validateGeometry(path, context);
    }
    // Same geometry verifier for requested and independently integrated motion.
    // No duplicate polynomial/collision implementation for hover or braking.
    MovementBodyCheck validateGeometry(MovementTrajectory& path, WorkContext& context) {
        if (obstacles.empty())
            return answer(MovementStatus::ready);
        struct Interval {
            double a, b;
            unsigned depth;
        };
        std::pmr::vector<Interval> pending(&context.memory);
        pending.push_back({0, path.duration(), 0});
        while (!pending.empty()) {
            if (!context.work.consume(1))
                return answer(MovementStatus::workLimit);
            const auto interval = pending.back();
            pending.pop_back();
            const auto bound = path.bounds(interval.a, interval.b);
            if (bound.status != MovementStatus::ready)
                return answer(bound.status);
            auto low = bound.bounds->minimum() - half, high = bound.bounds->maximum() + half;
            const auto infinity = std::numeric_limits<double>::infinity();
            low = {std::nextafter(low.x, -infinity),
                   std::nextafter(low.y, -infinity),
                   std::nextafter(low.z, -infinity)};
            high = {std::nextafter(high.x, infinity),
                    std::nextafter(high.y, infinity),
                    std::nextafter(high.z, infinity)};
            const auto swept = Aabb::fromCorners(low, high);
            requirePhysics(bool(swept), "body envelope representable");
            if (std::none_of(obstacles.begin(), obstacles.end(), [&](const auto& box) {
                    return swept->overlaps(box);
                }))
                continue;
            const auto middle = interval.a + (interval.b - interval.a) / 2;
            const auto sample = path.sample(middle);
            if (sample.status != MovementStatus::ready)
                return answer(sample.status);
            const auto actual =
                Aabb::fromCorners(sample.sample.position - half, sample.sample.position + half);
            requirePhysics(bool(actual), "body sample representable");
            if (std::any_of(obstacles.begin(), obstacles.end(), [&](const auto& box) {
                    return actual->overlaps(box);
                }))
                return answer(MovementStatus::refused, MovementRefusal::collision);
            if (interval.depth == maximumSubdivision || middle == interval.a
                || middle == interval.b)
                return answer(MovementStatus::unsupported, MovementRefusal::coverage);
            pending.push_back({middle, interval.b, interval.depth + 1});
            pending.push_back({interval.a, middle, interval.depth + 1});
        }
        return answer(MovementStatus::ready);
    }
};
} // namespace rgn::studio::simulation
