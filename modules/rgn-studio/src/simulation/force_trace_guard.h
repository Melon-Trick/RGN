// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/motion/avoidance.h>

namespace rgn::studio::simulation {
// The provider samples independently controlled bodies at the same physical
// time as self, with self at a stable index. Its result owns only one snapshot
// for this synchronous check. Sampling cannot actuate or reenter the host.
class ForceTraceGuard {
public:
    ForceTraceGuard(AvoidanceTraceLimits limits,
                    std::size_t selfIndex,
                    double holdDuration) noexcept
        : limits_(limits), selfIndex_(selfIndex), holdDuration_(holdDuration) {}
    virtual ~ForceTraceGuard() = default;
    double holdDuration() const noexcept {
        return holdDuration_;
    }
    // Sample availability and validity of the earlier displacement promise
    // are independent. A lost sample can preserve the promise. A changed or
    // absent revision invalidates every trace proved under the old promise.
    virtual bool observationsAvailable(double time) const noexcept = 0;
    virtual std::optional<SourceRevision> boundsRevision() const noexcept = 0;
    AvoidancePopulationBuild sample(const MovementObservation& self, WorkContext& context) const {
        const auto revision = boundsRevision();
        if (!revision)
            return {NeighborStatus::stale, {}};
        auto result = population(self, context);
        if (boundsRevision() != revision)
            return {NeighborStatus::stale, {}};
        return result;
    }
    MovementBodyCheck
    verify(const MovementObservation& self, MovementTrajectory& trace, WorkContext& context) const {
        const auto revision = boundsRevision();
        const MovementBodyCheck stale{MovementStatus::stale,
                                      MovementRefusal::none,
                                      MovementCoverage::wholeMovement,
                                      self.source};
        if (!revision)
            return stale;
        const auto sample = population(self, context);
        if (sample.status == NeighborStatus::ready && sample.population) {
            const auto checked =
                verifyAvoidanceTrace(*sample.population, selfIndex_, self, trace, limits_, context);
            return boundsRevision() == revision ? checked : stale;
        }
        auto status = MovementStatus::invalidInput;
        auto refusal = MovementRefusal::none;
        switch (sample.status) {
            case NeighborStatus::missingCoverage:
                status = MovementStatus::unsupported;
                refusal = MovementRefusal::coverage;
                break;
            case NeighborStatus::stale:
                status = MovementStatus::stale;
                break;
            case NeighborStatus::workLimit:
                status = MovementStatus::workLimit;
                break;
            case NeighborStatus::memoryLimit:
                status = MovementStatus::memoryLimit;
                break;
            case NeighborStatus::allocationFailure:
                status = MovementStatus::allocationFailure;
                break;
            case NeighborStatus::resourceFailure:
                status = MovementStatus::callbackFailure;
                break;
            case NeighborStatus::numericRange:
                status = MovementStatus::numericRange;
                break;
            case NeighborStatus::actorLimit:
            case NeighborStatus::outputLimit:
                status = MovementStatus::phaseLimit;
                break;
            default:
                break;
        }
        return {status, refusal, MovementCoverage::wholeMovement, self.source};
    }

private:
    virtual AvoidancePopulationBuild population(const MovementObservation&, WorkContext&) const = 0;
    AvoidanceTraceLimits limits_;
    std::size_t selfIndex_;
    double holdDuration_;
};
} // namespace rgn::studio::simulation
