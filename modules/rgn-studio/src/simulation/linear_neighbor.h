// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "body_boxes.h"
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

// Authored development actor. Its position depends only on the physical
// clock and its own law. It has no execution owner or reciprocal policy.
class LinearNeighbor final : public ForceTraceGuard {
public:
    LinearNeighbor(const BodyBoxes& self, LinearNeighborSettings settings)
        : ForceTraceGuard(settings.trace, 0, settings.holdDuration), self_(self),
          settings_(std::move(settings)) {}
    LinearNeighbor(const LinearNeighbor&) = delete;
    LinearNeighbor& operator=(const LinearNeighbor&) = delete;

    bool observationsAvailable(double time) const noexcept override {
        return !settings_.observationsUntil || time <= *settings_.observationsUntil;
    }
    std::optional<SourceRevision> boundsRevision() const noexcept override {
        return boundsRevoked_ ? std::nullopt : std::optional(settings_.source);
    }
    void revokeBounds() noexcept {
        boundsRevoked_ = true;
    }
    std::span<const Aabb> parts() const noexcept {
        return settings_.shape.parts();
    }

    std::optional<MovementObservation> observe(double time) const noexcept {
        if (!std::isfinite(time) || time < 0)
            return {};
        const auto initial = settings_.initial;
        const auto velocity = settings_.velocity;
        const Vec3 position{std::fma(velocity.x, time, initial.x),
                            std::fma(velocity.y, time, initial.y),
                            std::fma(velocity.z, time, initial.z)};
        if (!position.finite())
            return {};
        // A nonnegative binary64 timestamp has an ordered bit representation.
        // O(1) arithmetic and state, with one version per distinct sampled time.
        const auto version = std::bit_cast<std::uint64_t>(time == 0 ? 0. : time) + 1;
        return MovementObservation{
            settings_.body, settings_.source, version, time, {position, velocity, {}, 0}, {}};
    }

private:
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
        const auto speed = settings_.population.maximumActorSpeed;
        const auto square = [](double value) {
            return interval_detail::mul({value, value}, {value, value});
        };
        const auto velocity = settings_.velocity;
        const auto squared = interval_detail::add(
            interval_detail::add(square(velocity.x), square(velocity.y)), square(velocity.z));
        const auto limit = square(speed);
        if (!std::isfinite(speed) || speed < 0 || !squared.valid() || !limit.valid()
            || squared.hi > limit.lo)
            return {NeighborStatus::invalidSettings, {}};
        const auto peer = observe(self.time);
        if (!peer || snapshots_ == std::numeric_limits<std::uint64_t>::max())
            return {NeighborStatus::numericRange, {}};
        const auto position = self.state.position;
        const auto center = Aabb::fromCorners(position, position);
        const auto selfBox = center ? outerBodyBox(*center, self_.envelope()) : std::nullopt;
        // The peer's physical law is the affine line. Enclose its exact
        // position around the rounded FMA sample before adding its hitboxes.
        // Fixed three coordinates, O(1) time and scratch.
        using interval_detail::down;
        using interval_detail::up;
        const auto p = peer->state.position;
        const auto peerCenter =
            Aabb::fromCorners({down(p.x), down(p.y), down(p.z)}, {up(p.x), up(p.y), up(p.z)});
        const auto peerBox =
            peerCenter ? outerBodyBox(*peerCenter, settings_.shape.envelope()) : std::nullopt;
        if (!selfBox || !peerBox)
            return {NeighborStatus::numericRange, {}};
        const std::array observations{
            NeighborObservation{self, *selfBox, NeighborKnowledge::linearVelocity, {}},
            NeighborObservation{*peer, *peerBox, NeighborKnowledge::linearVelocity, {}}};
        const auto built = NeighborPopulationBuilder()
                               .observations(observations)
                               .build({{settings_.populationIdentity, ++snapshots_},
                                       settings_.trace.frame,
                                       self.time,
                                       cutoff.value_or(self.time),
                                       settings_.coverage},
                                      settings_.neighbors,
                                      context.work,
                                      context.memory);
        if (!built.source)
            return {built.status, {}};
        return AvoidancePopulation::prepare(built.source, settings_.population, context.work);
    }
    const BodyBoxes& self_;
    const LinearNeighborSettings settings_;
    mutable std::uint64_t snapshots_{};
    bool boundsRevoked_{};
};
} // namespace rgn::studio::simulation
