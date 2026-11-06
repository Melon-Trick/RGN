// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "../detail/flock_sample.h"
#include <rgn/motion/avoidance.h>
#include <rgn/support/interval_arithmetic.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace rgn {
namespace {
bool nonnegative(double value) noexcept {
    return std::isfinite(value) && value >= 0;
}
bool valid(const FlockInfluence& influence) noexcept {
    return nonnegative(influence.radius) && nonnegative(influence.weight)
           && (influence.weight == 0 || influence.radius > 0);
}
bool sameObservation(const MovementObservation& left, const MovementObservation& right) noexcept {
    return left.body.value == right.body.value && left.source == right.source
           && left.version == right.version && left.time == right.time && left.state == right.state
           && left.owner == right.owner;
}
std::optional<Aabb> queryEnvelope(Vec3 position, double radius, double hull) noexcept {
    using namespace interval_detail;
    const auto expanded = add({radius, radius}, {hull, hull});
    const Interval offset{-expanded.hi, expanded.hi};
    const auto x = translated(offset, position.x);
    const auto y = translated(offset, position.y);
    const auto z = translated(offset, position.z);
    if (!expanded.valid() || !x.valid() || !y.valid() || !z.valid())
        return {};
    return Aabb::fromCorners({x.lo, y.lo, z.lo}, {x.hi, y.hi, z.hi});
}
Vec3 interpolate(Vec3 left, Vec3 right, double amount) noexcept {
    return {std::lerp(left.x, right.x, amount),
            std::lerp(left.y, right.y, amount),
            std::lerp(left.z, right.z, amount)};
}
struct MeanVelocity {
    std::size_t count{};
    std::optional<Vec3> value;
    void offer(std::optional<Vec3> sample) noexcept {
        if (!sample)
            return;
        ++count;
        value = value ? interpolate(*value, *sample, 1 / static_cast<double>(count)) : *sample;
    }
};
std::optional<Vec3> blend(const FlockPreferences& preferences,
                          const FlockSettings& settings) noexcept {
    const std::array values{preferences.separation, preferences.cohesion, preferences.alignment};
    const std::array weights{
        settings.separation.weight, settings.cohesion.weight, settings.alignment.weight};
    double largest{};
    for (std::size_t i = 0; i < values.size(); ++i)
        if (values[i])
            largest = std::max(largest, weights[i]);
    std::optional<Vec3> result;
    double total{};
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (!values[i])
            continue;
        const auto weight = weights[i] / largest;
        if (weight == 0)
            continue;
        total += weight;
        result = result ? interpolate(*result, *values[i], weight / total) : values[i];
    }
    return result;
}
} // namespace

FlockResult evaluateFlock(const AvoidancePopulation& population,
                          std::size_t selfIndex,
                          const MovementObservation& observation,
                          SourceRevision frame,
                          FlockMembership membership,
                          const FlockSettings& settings,
                          std::span<std::size_t> scratch,
                          WorkBudget& work) noexcept {
    const auto before = work.used();
    std::size_t candidates{};
    const auto fail = [&](NeighborStatus status) {
        return FlockResult{status, {}, candidates, work.used() - before};
    };
    if (!work.consume(1))
        return fail(NeighborStatus::workLimit);
    if (!valid(settings.separation) || !valid(settings.cohesion) || !valid(settings.alignment)
        || !nonnegative(settings.separationSpeed) || !nonnegative(settings.cohesionSpeed))
        return fail(NeighborStatus::invalidSettings);
    const auto* source = population.source();
    if (!source || selfIndex >= source->observations().size()
        || membership.groups.size() != source->observations().size())
        return fail(NeighborStatus::invalidInput);
    const auto& description = source->description();
    if (frame != description.frame)
        return fail(NeighborStatus::incompatibleFrame);
    const auto actors = source->observations();
    if (membership.population != description.revision
        || !sameObservation(actors[selfIndex].observation, observation))
        return fail(NeighborStatus::stale);
    const auto group = membership.groups[selfIndex];
    if (group == 0)
        return fail(NeighborStatus::invalidInput);
    double radius{};
    for (const auto& influence : {settings.separation, settings.cohesion, settings.alignment})
        if (influence.weight > 0)
            radius = std::max(radius, influence.radius);
    if (radius == 0)
        return {NeighborStatus::ready, FlockPreferences{}, 0, work.used() - before};

    const auto envelope =
        queryEnvelope(observation.state.position, radius, population.settings().maximumActorRadius);
    if (!envelope)
        return fail(NeighborStatus::numericRange);
    const auto query =
        source->query({description.revision, frame, observation.time, *envelope, observation.body},
                      scratch,
                      work);
    candidates = query.status == NeighborStatus::ready ? query.count : query.requiredCount;
    if (work.exhausted())
        return fail(NeighborStatus::workLimit);
    if (query.status != NeighborStatus::ready)
        return fail(query.status);
    if (query.count > scratch.size())
        return fail(NeighborStatus::outputLimit);

    // K overlaps are charged once. Membership is O(1) by snapshot index.
    // O(K) accumulation and O(1) local state beyond caller-owned index scratch.
    // Interpolating the running means avoids unbounded velocity/position sums.
    // The spatial query and physical admission are separate work.
    MeanVelocity separation, cohesion, alignment;
    for (const auto index : scratch.first(query.count)) {
        if (!work.consume(1))
            return fail(NeighborStatus::workLimit);
        if (index >= actors.size() || index == selfIndex)
            return fail(NeighborStatus::invalidInput);
        if (membership.groups[index] != group)
            continue;
        const auto& actor = actors[index];
        const auto displacement = actor.observation.state.position - observation.state.position;
        const auto distance = displacement.length();
        if (!std::isfinite(distance))
            return fail(NeighborStatus::numericRange);
        const steering_detail::FlockSample sample{actor, displacement, distance};
        separation.offer(steering_detail::separate(sample, settings));
        cohesion.offer(steering_detail::cohere(sample, settings));
        alignment.offer(steering_detail::align(sample, settings));
    }
    FlockPreferences result{separation.value, cohesion.value, alignment.value, {}};
    result.velocity = blend(result, settings);
    return {NeighborStatus::ready, result, candidates, work.used() - before};
}
} // namespace rgn
