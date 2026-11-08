// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "avoidance_snapshot.h"
#include "plan.h"
#include <rgn/motion/flock.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <limits>

namespace {
using namespace rgn;
using namespace rgn_java;

FlockInfluence influence(const RgnFlockInfluence& term) noexcept {
    return {term.radius, term.weight};
}

void storePreference(const std::optional<Vec3>& preference,
                     RgnVec3& value,
                     uint32_t& present) noexcept {
    if (preference) {
        value = wire(*preference);
        present = 1;
    }
}
} // namespace

extern "C" RgnStatus rgnSteeringEvaluateFlock(const RgnAvoidanceSnapshot* snapshot,
                                              const RgnFlockInput* input,
                                              const uint64_t* groups,
                                              uint64_t groupCount,
                                              RgnFlockReport* output) {
    if (!output)
        return rgnInvalid;
    *output = {};
    const AvoidancePopulation* population{};
    if (const auto status = borrowPopulation(snapshot, population); status != rgnReady)
        return status;
    const auto actorCount = population->source()->observations().size();
    if (!input || !groups || !valid(input->observed) || groupCount != actorCount
        || input->actorIndex >= actorCount
        || groupCount > static_cast<uint64_t>(std::numeric_limits<std::ptrdiff_t>::max())
                            / sizeof(*groups))
        return rgnInvalid;

    const auto capacity =
        static_cast<std::size_t>(std::min(groupCount - 1, input->maximumCandidates));
    if (groupCount > input->maximumGroupBytes / sizeof(*groups)
        || capacity > input->maximumScratchBytes / sizeof(std::size_t)
        || input->maximumScratchBytes > std::numeric_limits<std::size_t>::max())
        return rgnMemoryLimit;
    WorkBudget work(input->work);
    if (!work.consume(capacity))
        return rgnWorkLimit;

    // Borrow the A uint64_t groups as the same native element type in O(1)
    // setup and no retained bytes. Initialize K scratch indices in O(K)
    // work and temporary bytes before charging the native query and blend.
    QuotaResource quota(input->maximumScratchBytes, *std::pmr::new_delete_resource());
    try {
        std::pmr::vector<std::size_t> scratch(capacity, &quota);
        const FlockSettings settings{influence(input->separation),
                                     influence(input->cohesion),
                                     influence(input->alignment),
                                     input->separationSpeed,
                                     input->cohesionSpeed};
        const auto result = evaluateFlock(*population,
                                          input->actorIndex,
                                          observation(input->observed),
                                          revision(input->frame),
                                          {revision(input->population), {groups, actorCount}},
                                          settings,
                                          scratch,
                                          work);
        output->work = work.used();
        output->candidates = result.candidates;
        output->scratchPeakBytes = quota.peak();
        if (const auto& preferences = result.preferences) {
            storePreference(preferences->separation, output->separation, output->hasSeparation);
            storePreference(preferences->cohesion, output->cohesion, output->hasCohesion);
            storePreference(preferences->alignment, output->alignment, output->hasAlignment);
            storePreference(preferences->velocity, output->velocity, output->hasVelocity);
        }
        return neighborStatus(result.status);
    } catch (const std::bad_alloc&) {
        output->work = work.used();
        return quota.exhausted() ? rgnMemoryLimit : rgnAllocationFailure;
    } catch (...) {
        output->work = work.used();
        return rgnNativeFailure;
    }
}
