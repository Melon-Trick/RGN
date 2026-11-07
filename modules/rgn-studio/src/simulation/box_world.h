// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "body_boxes.h"
#include "scene/box_index.h"
#include <rgn/movement/movement.h>
#include <cmath>
#include <numeric>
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
// Development-only box assembly, uniform gravity, horizontal reference contact plane.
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
        : BoxBodyWorld(body, source, gravity, BodyBoxes(half), impulses, plane, depth) {}
    BoxBodyWorld(MovementBody body,
                 SourceRevision source,
                 Vec3 gravity,
                 BodyBoxes shape,
                 bool impulses,
                 double plane,
                 unsigned depth)
        : version(source), field(gravity), shape(std::move(shape)), kicks(impulses), body(body),
          plane(plane), maximumSubdivision(depth) {}
    SourceRevision version;
    Vec3 field;
    BodyBoxes shape;
    bool kicks;
    MovementBody body;
    double plane;
    unsigned maximumSubdivision;
    std::vector<Aabb> obstacles;
    // Optional immutable geometry borrowed from a published development scene.
    std::span<const Aabb> sceneObstacles;
    const BoxIndex* obstacleIndex{}; // Same immutable solids, borrowed for the regional run.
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
        return validateGeometry(path, *whole.bounds, context);
    }
    MovementBodyCheck
    validateActual(MovementBody actual, MovementTrajectory& path, WorkContext& context) override {
        if (!context.work.consume(1))
            return answer(MovementStatus::workLimit);
        if (actual.value != body.value)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        if (!std::isfinite(path.duration()) || path.duration() < 0)
            return answer(MovementStatus::invalidInput);
        const auto whole = path.bounds(0, path.duration());
        if (whole.status != MovementStatus::ready)
            return answer(whole.status);
        if (!whole.bounds)
            return answer(MovementStatus::invalidInput);
        return validateGeometry(path, *whole.bounds, context);
    }

private:
    std::span<const Aabb> solids() const noexcept {
        return sceneObstacles.empty() ? std::span<const Aabb>(obstacles) : sceneObstacles;
    }
    std::optional<bool> overlapsObstacle(const Aabb& box, WorkContext& context) const {
        if (obstacleIndex) {
            bool overlap = false;
            if (!obstacleIndex->visitOverlapping(box, context.work, [&](const Aabb&) {
                    overlap = true;
                    return false;
                }))
                return {};
            return overlap;
        }
        for (const auto& obstacle : solids()) {
            if (!context.work.consume(1))
                return {};
            if (box.overlaps(obstacle))
                return true;
        }
        return false;
    }
    // Same verifier for requested and independently integrated motion. For P
    // parts, B obstacles and depth D, O(2^D * P * (B+1)) work and O(D) scratch
    // worst case, excluding trajectory callbacks/allocator. A conclusive first
    // interval needs no allocation. Each interval, part and tested pair is charged.
    MovementBodyCheck
    validateGeometry(MovementTrajectory& path, const Aabb& whole, WorkContext& context) {
        if (solids().empty())
            return answer(outerBodyBox(whole, shape.envelope()) ? MovementStatus::ready
                                                                : MovementStatus::numericRange);
        struct Interval {
            double begin, end;
            unsigned depth;
        };
        std::pmr::vector<Interval> pending(&context.memory);
        Interval interval{0, path.duration(), 0};
        auto bound = MovementBoundsResult{MovementStatus::ready, whole};
        const bool stationary = whole.minimum() == whole.maximum();
        bool unproven = false;
        for (;;) {
            if (!context.work.consume(1))
                return answer(MovementStatus::workLimit);
            if (bound.status != MovementStatus::ready)
                return answer(bound.status);
            if (!bound.bounds)
                return answer(MovementStatus::invalidInput);
            bool uncertain = false;
            for (const auto& part : shape.parts()) {
                if (!context.work.consume(1))
                    return answer(MovementStatus::workLimit);
                const auto swept = outerBodyBox(*bound.bounds, part);
                if (!swept)
                    return answer(MovementStatus::numericRange);
                const auto overlap = overlapsObstacle(*swept, context);
                if (!overlap)
                    return answer(MovementStatus::workLimit);
                if (*overlap) {
                    uncertain = true;
                    break;
                }
            }
            if (uncertain) {
                const auto middle = std::midpoint(interval.begin, interval.end);
                const auto instant = path.bounds(middle, middle);
                if (instant.status != MovementStatus::ready)
                    return answer(instant.status);
                if (!instant.bounds)
                    return answer(MovementStatus::invalidInput);
                for (const auto& part : shape.parts()) {
                    if (!context.work.consume(1))
                        return answer(MovementStatus::workLimit);
                    const auto witness = innerBodyBox(*instant.bounds, part);
                    if (!witness)
                        continue;
                    const auto overlap = overlapsObstacle(*witness, context);
                    if (!overlap)
                        return answer(MovementStatus::workLimit);
                    if (*overlap)
                        return answer(MovementStatus::refused, MovementRefusal::collision);
                }
                if (interval.depth < maximumSubdivision && middle > interval.begin
                    && middle < interval.end && !stationary) {
                    pending.push_back({middle, interval.end, interval.depth + 1});
                    interval = {interval.begin, middle, interval.depth + 1};
                    bound = path.bounds(interval.begin, interval.end);
                    continue;
                }
                // A later interval can still witness contact. Remember this
                // uncovered interval in O(1) space and preserve the same budget.
                unproven = true;
            }
            if (pending.empty())
                return unproven ? answer(MovementStatus::unsupported, MovementRefusal::coverage)
                                : answer(MovementStatus::ready);
            interval = pending.back();
            pending.pop_back();
            bound = path.bounds(interval.begin, interval.end);
        }
    }
};
} // namespace rgn::studio::simulation
