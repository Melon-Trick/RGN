// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "body_boxes.h"
#include "external_neighbor_feed.h"
#include "force_trace_guard.h"
#include <array>
#include <bit>
#include <cmath>
#include <limits>
#include <utility>

namespace rgn::studio::simulation {
struct LinearNeighborSettings {
    MovementBody body;
    SourceRevision source;
    std::uint64_t populationIdentity;
    Vec3 initial, velocity;
    BodyBoxes shape;
    std::optional<Aabb> coverage;
    std::optional<double> observationsUntil;
    NeighborLimits neighbors;
    AvoidancePopulationSettings population;
    AvoidanceTraceLimits trace;
    double holdDuration;
};
struct LinearActor {
    MovementBody body;
    Vec3 initial, velocity;
    BodyBoxes shape;
};

// Authored development actor. Its position depends only on the physical
// clock and its own law. It has no execution owner or reciprocal policy.
class LinearNeighbor final : public ForceTraceGuard, public ExternalNeighborFeed {
public:
    // Additional actors share the primary actor's clock, source revision
    // and observation limits. The immutable span outlives this provider.
    LinearNeighbor(const BodyBoxes& self,
                   LinearNeighborSettings settings,
                   std::span<const LinearActor> additional = {})
        : ForceTraceGuard(settings.trace, 0, settings.holdDuration), self_(self),
          settings_(std::move(settings)), additional_(additional) {}
    LinearNeighbor(const LinearNeighbor&) = delete;
    LinearNeighbor& operator=(const LinearNeighbor&) = delete;

    bool observationsAvailable(double time) const noexcept override {
        return !settings_.observationsUntil || time <= *settings_.observationsUntil;
    }
    std::optional<SourceRevision> boundsRevision() const noexcept override {
        return boundsRevoked_ ? std::nullopt : std::optional(settings_.source);
    }
    std::optional<ExternalNeighborBounds> bounds() const noexcept override {
        const auto revision = boundsRevision();
        return revision
                   ? std::optional{ExternalNeighborBounds{*revision,
                                                          std::numeric_limits<double>::max(),
                                                          settings_.population.maximumActorSpeed}}
                   : std::nullopt;
    }
    ExternalNeighborCapture capture(double time,
                                    NeighborSample sample,
                                    ExternalNeighborSink& output,
                                    WorkContext& context) const override {
        if (!boundsRevision()
            || (sample == NeighborSample::observed && !observationsAvailable(time)))
            return {NeighborStatus::stale};
        if (!settings_.coverage)
            return {NeighborStatus::missingCoverage};
        if (additional_.size() >= output.remaining())
            return {NeighborStatus::actorLimit};
        // One affine sample and one outer envelope per external actor. O(E)
        // time and appended storage; the caller builds the combined index.
        if (!context.work.consume(additional_.size() + 1))
            return {NeighborStatus::workLimit};
        const auto append =
            [&](MovementBody body, Vec3 initial, Vec3 velocity, const BodyBoxes& shape) {
                if (!validSpeed(velocity))
                    return NeighborStatus::invalidSettings;
                const auto observed = observeActor(body, initial, velocity, time);
                const auto actor = observed ? snapshotActor(*observed, shape) : std::nullopt;
                if (!actor)
                    return NeighborStatus::numericRange;
                return output.offer(*actor) ? NeighborStatus::ready : NeighborStatus::actorLimit;
            };
        if (const auto status =
                append(settings_.body, settings_.initial, settings_.velocity, settings_.shape);
            status != NeighborStatus::ready)
            return {status};
        for (const auto& actor : additional_)
            if (const auto status = append(actor.body, actor.initial, actor.velocity, actor.shape);
                status != NeighborStatus::ready)
                return {status};
        return {NeighborStatus::ready, settings_.trace.frame, settings_.coverage};
    }
    void revokeBounds() noexcept {
        boundsRevoked_ = true;
    }
    std::span<const Aabb> parts() const noexcept {
        return settings_.shape.parts();
    }

    std::optional<MovementObservation> observe(double time) const noexcept {
        return observeActor(settings_.body, settings_.initial, settings_.velocity, time);
    }

    // Planning exclusion for the single authored affine actor over a bounded
    // range of possible phase starts. O(1) time and storage. Each start still
    // gets its own live proof. Enlarge the center sweep by the live guard's
    // two body radius caps, tracking error, clearance and worst phase reach.
    std::optional<Aabb> planningExclusion(double first, double last) const noexcept {
        const auto proof = bounds();
        if (!proof || !additional_.empty() || !settings_.coverage || !observationsAvailable(first)
            || last < first || last > proof->validUntil || !validSpeed(settings_.velocity))
            return {};
        const auto a = observe(first), b = observe(last);
        if (!a || !b)
            return {};
        using namespace interval_detail;
        const auto point = [](double value) { return Interval{value, value}; };
        const auto& options = settings_.population;
        if (!(options.horizon > 0) || !(options.maximumActorRadius > 0) || !(options.clearance >= 0)
            || !(settings_.trace.trackingError >= 0))
            return {};
        const auto padding = add(
            add(mul(point(2), point(options.maximumActorRadius)),
                point(settings_.trace.trackingError)),
            add(point(options.clearance), mul(point(options.horizon), point(proof->maximumSpeed))));
        if (!padding.valid())
            return {};
        const auto start = a->state.position, end = b->state.position;
        const auto lower = [&](double x, double y) {
            return down(down(std::min(x, y)) - padding.hi);
        };
        const auto upper = [&](double x, double y) { return up(up(std::max(x, y)) + padding.hi); };
        return Aabb::fromCorners(
            {lower(start.x, end.x), lower(start.y, end.y), lower(start.z, end.z)},
            {upper(start.x, end.x), upper(start.y, end.y), upper(start.z, end.z)});
    }

private:
    std::optional<MovementObservation>
    observeActor(MovementBody body, Vec3 initial, Vec3 velocity, double time) const noexcept {
        if (!std::isfinite(time) || time < 0)
            return {};
        const Vec3 position{std::fma(velocity.x, time, initial.x),
                            std::fma(velocity.y, time, initial.y),
                            std::fma(velocity.z, time, initial.z)};
        if (!position.finite())
            return {};
        // A nonnegative binary64 timestamp has an ordered bit representation.
        // O(1) arithmetic and state, with one version per distinct sampled time.
        const auto version = std::bit_cast<std::uint64_t>(time == 0 ? 0. : time) + 1;
        return MovementObservation{
            body, settings_.source, version, time, {position, velocity, {}, 0}, {}};
    }

    bool validSpeed(Vec3 velocity) const noexcept {
        const auto speed = settings_.population.maximumActorSpeed;
        const auto square = [](double value) {
            return interval_detail::mul({value, value}, {value, value});
        };
        const auto squared = interval_detail::add(
            interval_detail::add(square(velocity.x), square(velocity.y)), square(velocity.z));
        const auto limit = square(speed);
        return std::isfinite(speed) && speed >= 0 && squared.valid() && limit.valid()
               && squared.hi <= limit.lo;
    }

    static std::optional<NeighborObservation> snapshotActor(const MovementObservation& peer,
                                                            const BodyBoxes& shape) noexcept {
        // The physical law is affine. Enclose its exact position around the
        // rounded FMA sample before adding hitboxes. Fixed 3D, O(1) work/scratch.
        using interval_detail::down;
        using interval_detail::up;
        const auto p = peer.state.position;
        const auto center =
            Aabb::fromCorners({down(p.x), down(p.y), down(p.z)}, {up(p.x), up(p.y), up(p.z)});
        const auto box = center ? outerBodyBox(*center, shape.envelope()) : std::nullopt;
        if (!box)
            return {};
        return NeighborObservation{peer, *box, NeighborKnowledge::linearVelocity, {}};
    }

    AvoidancePopulationBuild publish(std::span<const NeighborObservation> observations,
                                     double time,
                                     WorkContext& context) const {
        const auto built = NeighborPopulationBuilder()
                               .observations(observations)
                               .build({{settings_.populationIdentity, ++snapshots_},
                                       settings_.trace.frame,
                                       time,
                                       settings_.observationsUntil.value_or(time),
                                       settings_.coverage},
                                      settings_.neighbors,
                                      context.work,
                                      context.memory);
        if (!built.source)
            return {built.status, {}};
        return AvoidancePopulation::prepare(built.source, settings_.population, context.work);
    }

    AvoidancePopulationBuild population(const MovementObservation& self,
                                        WorkContext& context) const override {
        if (!context.work.consume(1))
            return {NeighborStatus::workLimit, {}};
        if (boundsRevoked_)
            return {NeighborStatus::stale, {}};
        const auto cutoff = settings_.observationsUntil;
        if (cutoff && (!std::isfinite(*cutoff) || *cutoff < 0))
            return {NeighborStatus::invalidSettings, {}};
        if (!observationsAvailable(self.time))
            return {NeighborStatus::stale, {}};
        if (!validSpeed(settings_.velocity))
            return {NeighborStatus::invalidSettings, {}};
        const auto peer = observe(self.time);
        if (!peer || snapshots_ == std::numeric_limits<std::uint64_t>::max())
            return {NeighborStatus::numericRange, {}};
        const auto position = self.state.position;
        const auto center = Aabb::fromCorners(position, position);
        const auto selfBox = center ? outerBodyBox(*center, self_.envelope()) : std::nullopt;
        const auto primary = snapshotActor(*peer, settings_.shape);
        if (!selfBox || !primary)
            return {NeighborStatus::numericRange, {}};
        const std::array observations{
            NeighborObservation{self, *selfBox, NeighborKnowledge::linearVelocity, {}}, *primary};
        if (additional_.empty())
            return publish(observations, self.time, context);
        const auto limit = settings_.neighbors.maximumActors;
        if (limit < observations.size() || additional_.size() > limit - observations.size())
            return {NeighborStatus::actorLimit, {}};
        if (!context.work.consume(additional_.size()))
            return {NeighborStatus::workLimit, {}};
        // O(P) work and quota-backed scratch for P additional affine samples,
        // excluding the index build. The common two-body path uses the stack.
        std::pmr::vector<NeighborObservation> stream(&context.memory);
        const auto count = observations.size() + additional_.size();
        if (count > stream.max_size())
            return {NeighborStatus::memoryLimit, {}};
        try {
            stream.reserve(count);
        } catch (const std::bad_alloc&) {
            return {NeighborStatus::allocationFailure, {}};
        }
        stream.insert(stream.end(), observations.begin(), observations.end());
        for (const auto& actor : additional_) {
            if (!validSpeed(actor.velocity))
                return {NeighborStatus::invalidSettings, {}};
            const auto motion = observeActor(actor.body, actor.initial, actor.velocity, self.time);
            const auto snapshot = motion ? snapshotActor(*motion, actor.shape) : std::nullopt;
            if (!snapshot)
                return {NeighborStatus::numericRange, {}};
            stream.push_back(*snapshot);
        }
        return publish(stream, self.time, context);
    }
    const BodyBoxes& self_;
    const LinearNeighborSettings settings_;
    const std::span<const LinearActor> additional_;
    mutable std::uint64_t snapshots_{};
    bool boundsRevoked_{};
};
} // namespace rgn::studio::simulation
