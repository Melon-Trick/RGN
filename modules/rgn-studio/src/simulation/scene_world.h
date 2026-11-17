// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "force_host.h"
#include "scene_clearance.h"
#include <rgn/movement/anchor_boundary.h>
#include <rgn/planning/ground_movement.h>

namespace rgn::studio::simulation {
struct Platform {
    double x0, x1, z0, z1;
};
// Optional coplanar horizontal supports, not arbitrary mesh collision physics. IDs are
// indices of these owned surfaces under the world revision. State generation
// maps Ground points to body centers; full-body validation remains mandatory.
struct SceneWorld : GroundStateSampler, ForceWorld, GroundContacts, MovementRouteClearanceProvider {
    SceneWorld(BoxBodyWorld body,
               std::vector<Platform> supports,
               std::optional<MovementAnchorBoundary> anchorBoundary = {})
        : physics(std::move(body)), platforms(std::move(supports)),
          anchorBoundary_(anchorBoundary) {}
    BoxBodyWorld physics;
    std::vector<Platform> platforms;
    // Optional finite host offers. Empty retains the un-oriented ground policy.
    std::vector<std::uint64_t> groundPoses;
    std::optional<Aabb> domain; // Explicit known world envelope for the free-space scene.
    // Opt-in mixed contacts. The global horizontal reference plane bounds
    // the lowest body position, including in gaps between platforms.
    std::optional<double> mixedContactTolerance;
    bool admits(const Aabb& body) const noexcept {
        return !domain
               || (domain->classify(body.minimum()) == PointRelation::inside
                   && domain->classify(body.maximum()) == PointRelation::inside);
    }
    MovementBodyCheck
    checkDomain(MovementTrajectory& path, WorkContext& context, const YawSweep* yaw = nullptr) {
        if (anchorBoundary_) {
            const auto checked = checkAnchorBoundary(*anchorBoundary_, revision(), path, context);
            if (checked.status != MovementStatus::ready)
                return checked;
        }
        // Whole-body domain inclusion, not point sampling. A conservative bound
        // crossing the boundary may be inconclusive (not actual escape), notably
        // for a late interval of an independently integrated cubic polynomial.
        // A successful first enclosure is O(1), allocation-free. Depth D:
        // O(2^D) bound queries worst case, O(D) DFS scratch under the
        // callback quota, plus bound/allocator costs. Every visited interval is
        // charged; unchanged outward padding and explicit depth/credits bound
        // refinement. No clipping, expanded domain or success at exhausted depth.
        if (!domain && !mixedContactTolerance)
            return physics.answer(MovementStatus::ready);
        const auto minimumReference = mixedContactTolerance ? plane() - *mixedContactTolerance : 0;
        if (mixedContactTolerance
            && (platforms.empty() || !std::isfinite(*mixedContactTolerance)
                || *mixedContactTolerance < 0 || !std::isfinite(minimumReference)))
            return physics.answer(MovementStatus::invalidSettings);
        if (!std::isfinite(path.duration()) || path.duration() < 0)
            return physics.answer(MovementStatus::invalidInput);
        struct Interval {
            double a, b;
            unsigned depth;
        };
        std::pmr::vector<Interval> pending(&context.memory);
        Interval interval{0, path.duration(), 0};
        for (;;) {
            if (!context.work.consume(1))
                return physics.answer(MovementStatus::workLimit);
            const auto bound = path.bounds(interval.a, interval.b);
            if (bound.status != MovementStatus::ready)
                return physics.answer(bound.status);
            if (!bound.bounds)
                return physics.answer(MovementStatus::invalidInput);
            const auto rotation = yaw ? yaw->yawRange(interval.a, interval.b) : std::nullopt;
            if (yaw && !rotation)
                return physics.answer(MovementStatus::unsupported, MovementRefusal::coverage);
            const auto swept = rotation ? rotation->outer(*bound.bounds, physics.shape.envelope())
                                        : outerBodyBox(*bound.bounds, physics.shape.envelope());
            if (!swept)
                return physics.answer(MovementStatus::numericRange);
            if (mixedContactTolerance && bound.bounds->maximum().y < minimumReference)
                return physics.answer(MovementStatus::refused, MovementRefusal::support);
            if (admits(*swept)
                && (!mixedContactTolerance || bound.bounds->minimum().y >= minimumReference)) {
                if (pending.empty())
                    return physics.answer(MovementStatus::ready);
                interval = pending.back();
                pending.pop_back();
                continue;
            }
            const auto middle = interval.a + (interval.b - interval.a) / 2;
            if (interval.depth == physics.maximumSubdivision || middle == interval.a
                || middle == interval.b)
                return physics.answer(MovementStatus::unsupported, MovementRefusal::coverage);
            pending.push_back({middle, interval.b, interval.depth + 1});
            interval = {interval.a, middle, interval.depth + 1};
        }
    }
    SourceRevision revision() const noexcept override {
        return physics.version;
    }
    Vec3 gravity() const noexcept override {
        return physics.field;
    }
    const YawActuatorProfile* yawActuator() const noexcept override {
        return physics.yawActuator();
    }
    MovementRouteClearance clearance(const MovementCandidate& candidate,
                                     const MovementModel& model,
                                     WorkContext& context) override {
        if (candidate.sourceRevision() != revision()
            || candidate.modelRevision() != model.revision())
            return {SearchSourceStatus::stale};
        if (candidate.request().body.value != physics.body.value)
            return {SearchSourceStatus::unsupported};
        if (anchorBoundary_)
            return {SearchSourceStatus::missingData};
        if (!context.work.consume(1))
            return {SearchSourceStatus::workLimit};
        const auto yaw = yawProgram(candidate);
        if (yaw.status != MovementStatus::ready)
            return {clearance_detail::sourceStatus(yaw.status)};
        const auto duration = candidate.request().duration;
        const auto reference = model.bounds(candidate, 0, duration, context);
        if (reference.status != MovementStatus::ready)
            return {clearance_detail::sourceStatus(reference.status)};
        if (!reference.bounds)
            return {SearchSourceStatus::invalid};
        const auto rotation = yaw.phase ? yaw.phase->yawRange(0, duration) : std::nullopt;
        if (yaw.phase && !rotation)
            return {SearchSourceStatus::unsupported};
        const auto& body = physics.shape.envelope();
        const auto swept = rotation ? rotation->outer(*reference.bounds, body)
                                    : outerBodyBox(*reference.bounds, body);
        if (!swept)
            return {SearchSourceStatus::numericRange};
        return clearance_detail::sceneClearance(*swept, domain, physics.solids(), context.work);
    }
    double plane() const noexcept override {
        return physics.plane;
    }
    std::optional<MovementSupport> contact(Vec3 position, Vec3 velocity) const override {
        if (position.y != plane() || velocity.y != 0)
            return {};
        for (std::size_t i = 0; i < platforms.size(); ++i) {
            const auto& p = platforms[i];
            if (position.x >= p.x0 && position.x <= p.x1 && position.z >= p.z0
                && position.z <= p.z1)
                return MovementSupport{i + 1};
        }
        return {};
    }
    bool covers(const Aabb& box) const override {
        for (const auto& p : platforms)
            if (box.minimum().x >= p.x0 && box.maximum().x <= p.x1 && box.minimum().z >= p.z0
                && box.maximum().z <= p.z1)
                return true;
        return false;
    }
    MovementBodyCheck
    validateActual(MovementBody body, MovementTrajectory& path, WorkContext& context) override {
        const auto* orientation = yawActuator() ? dynamic_cast<const YawSweep*>(&path) : nullptr;
        const auto check = checkDomain(path, context, orientation);
        if (check.status != MovementStatus::ready)
            return check;
        return physics.validateActual(body, path, context);
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t,
                              Vec3 point,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        if (!context.work.consume(1))
            return SearchSourceStatus::workLimit;
        const auto world = mesh.frame().toWorld(point);
        if (!world)
            return SearchSourceStatus::numericRange;
        // Ground rasterization can include obstacle tops. Only the declared
        // coplanar supports can produce states, with one raster cell of error.
        if (!platforms.empty()
            && std::abs(world->y + physics.shape.bottomOffset() - plane())
                   > mesh.settings().cellHeight + mesh.settings().maximumInputError)
            return SearchSourceStatus::ready;
        for (std::size_t i = 0; i < platforms.size(); ++i) {
            if (!context.work.consume(1))
                return SearchSourceStatus::workLimit;
            const auto& p = platforms[i];
            if (world->x < p.x0 || world->x > p.x1 || world->z < p.z0 || world->z > p.z1)
                continue;
            MovementState state{{world->x, plane(), world->z}, {}, MovementSupport{i + 1}, 0};
            if (groundPoses.empty()) {
                if (!sink.offer(state))
                    return SearchSourceStatus::invalid;
                continue;
            }
            // V offered poses per sampled support, O(V) time and O(1)
            // temporary storage. The sink charges and bounds retained states.
            for (const auto pose : groundPoses) {
                state.hostState = pose;
                if (!sink.offer(state))
                    return SearchSourceStatus::invalid;
            }
        }
        return SearchSourceStatus::ready;
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& path,
                               WorkContext& context) override {
        const auto program = yawProgram(candidate);
        if (program.status != MovementStatus::ready)
            return physics.answer(program.status, program.refusal);
        const auto* orientation = phaseSweep(path, program.phase);
        const auto check = checkDomain(path, context, orientation);
        if (check.status != MovementStatus::ready)
            return check;
        const auto& request = candidate.request();
        if (mixedContactTolerance) {
            // Two endpoint checks, O(P) work and O(1) scratch for P supports.
            // Reserve the worst-case scan before asking the contact oracle.
            const bool required = candidate.program().contact != MovementContact::endpointSupport;
            for (const auto* state : {&request.initial, &request.terminal}) {
                if (!context.work.consume(platforms.size()))
                    return physics.answer(MovementStatus::workLimit);
                if ((required && !state->support)
                    || contact(state->position, state->velocity) != state->support)
                    return physics.answer(MovementStatus::refused, MovementRefusal::support);
            }
        } else if (platforms.empty()) {
            if (candidate.request().initial.support || candidate.request().terminal.support
                || candidate.program().contact != MovementContact::endpointSupport)
                return physics.answer(MovementStatus::refused, MovementRefusal::support);
            return physics.validateBody(candidate, path, context, orientation);
        } else {
            for (const auto* state : {&request.initial, &request.terminal}) {
                if (!state->support || state->support->value == 0
                    || state->support->value > platforms.size())
                    return physics.answer(MovementStatus::refused, MovementRefusal::support);
                const auto& p = platforms[state->support->value - 1];
                if (state->position.y != plane() || state->position.x < p.x0
                    || state->position.x > p.x1 || state->position.z < p.z0
                    || state->position.z > p.z1)
                    return physics.answer(MovementStatus::refused, MovementRefusal::support);
            }
        }
        if (candidate.program().contact == MovementContact::continuousSupport) {
            struct Interval {
                double a, b;
                unsigned depth;
            };
            std::pmr::vector<Interval> pending(&context.memory);
            pending.push_back({0, path.duration(), 0});
            while (!pending.empty()) {
                if (!context.work.consume(1))
                    return physics.answer(MovementStatus::workLimit);
                const auto interval = pending.back();
                pending.pop_back();
                const auto bound = path.bounds(interval.a, interval.b);
                if (bound.status != MovementStatus::ready)
                    return physics.answer(bound.status);
                bool supported = false;
                for (const auto& p : platforms) {
                    if (!context.work.consume(1))
                        return physics.answer(MovementStatus::workLimit);
                    const auto low = bound.bounds->minimum(), high = bound.bounds->maximum();
                    if (low.y == plane() && high.y == plane() && low.x >= p.x0 && high.x <= p.x1
                        && low.z >= p.z0 && high.z <= p.z1)
                        supported = true;
                }
                if (supported)
                    continue;
                const auto middle = interval.a + (interval.b - interval.a) / 2;
                const auto sample = path.sample(middle);
                if (sample.status != MovementStatus::ready)
                    return physics.answer(sample.status);
                bool contact = false;
                for (const auto& p : platforms) {
                    if (!context.work.consume(1))
                        return physics.answer(MovementStatus::workLimit);
                    const auto pos = sample.sample.position;
                    if (pos.y == plane() && pos.x >= p.x0 && pos.x <= p.x1 && pos.z >= p.z0
                        && pos.z <= p.z1)
                        contact = true;
                }
                if (!contact)
                    return physics.answer(MovementStatus::refused, MovementRefusal::support);
                if (interval.depth == physics.maximumSubdivision || middle == interval.a
                    || middle == interval.b)
                    return physics.answer(MovementStatus::unsupported, MovementRefusal::coverage);
                pending.push_back({middle, interval.b, interval.depth + 1});
                pending.push_back({interval.a, middle, interval.depth + 1});
            }
        }
        return physics.validateBody(candidate, path, context, orientation);
    }

private:
    // The constraint travels with the world value and its source revision.
    std::optional<MovementAnchorBoundary> anchorBoundary_;
};
} // namespace rgn::studio::simulation
