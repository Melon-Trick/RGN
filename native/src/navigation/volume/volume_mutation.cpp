#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/navigation/volume/volume_mutation.h>
// NOLINTNEXTLINE(misc-include-cleaner): completes the private Volume::State used below.
#include <beyond_the_stars/navigation/volume/volume_state.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace beyond_the_stars::detail {

void VolumeMutation::detach(std::shared_ptr<Volume::State>& state) {
    if (state.use_count() != 1)
        state = std::make_shared<Volume::State>(*state);
}

std::size_t VolumeMutation::apply(std::shared_ptr<Volume::State>& state,
                                  Int3 dimensions,
                                  const OccupancyDelta& delta) {
    const std::size_t changeCount = delta.size();
    if (changeCount == 0)
        return 0;

    std::vector<Int3> affected;
    affected.reserve(delta.staticChanges.size() + delta.dynamicChanges.size());
    for (const auto& change : delta.staticChanges)
        affected.push_back(change.coordinate);
    for (const auto& change : delta.dynamicChanges)
        affected.push_back(change.coordinate);
    std::sort(affected.begin(), affected.end(), [](Int3 lhs, Int3 rhs) {
        if (lhs.z != rhs.z)
            return lhs.z < rhs.z;
        if (lhs.y != rhs.y)
            return lhs.y < rhs.y;
        return lhs.x < rhs.x;
    });
    affected.erase(std::unique(affected.begin(), affected.end()), affected.end());

    std::vector<bool> before;
    before.reserve(affected.size());
    const auto occupancyBefore = state->occupancyView();
    for (const Int3 coordinate : affected)
        before.push_back(occupancyBefore.occupied(coordinate));

    detach(state);
    for (const auto& change : delta.staticChanges) {
        if (change.occupied)
            static_cast<void>(state->occupied.insert(change.coordinate));
        else
            static_cast<void>(state->occupied.erase(change.coordinate));
    }
    for (const auto& change : delta.dynamicChanges) {
        if (change.delta > 0)
            state->dynamicOcclusionCounts.increment(change.coordinate);
        else
            static_cast<void>(state->dynamicOcclusionCounts.decrement(change.coordinate));
    }

    if (delta.rebuildDerivedState) {
        rebuildDerived(*state, dimensions);
        ++state->revision;
        return changeCount;
    }

    std::vector<std::pair<Int3, bool>> effectiveChanges;
    effectiveChanges.reserve(affected.size());
    std::optional<Int3> addedMinimum;
    std::optional<Int3> addedMaximum;
    std::optional<Int3> removedMinimum;
    std::optional<Int3> removedMaximum;
    const auto extend =
        [](Int3 coordinate, std::optional<Int3>& minimum, std::optional<Int3>& maximum) {
            if (!minimum) {
                minimum = coordinate;
                maximum = coordinate;
                return;
            }
            minimum->x = std::min(minimum->x, coordinate.x);
            minimum->y = std::min(minimum->y, coordinate.y);
            minimum->z = std::min(minimum->z, coordinate.z);
            maximum->x = std::max(maximum->x, coordinate.x);
            maximum->y = std::max(maximum->y, coordinate.y);
            maximum->z = std::max(maximum->z, coordinate.z);
        };

    const auto occupancyAfter = state->occupancyView();
    for (std::size_t index = 0; index < affected.size(); ++index) {
        const bool after = occupancyAfter.occupied(affected[index]);
        if (before[index] == after)
            continue;
        effectiveChanges.emplace_back(affected[index], after);
        if (after)
            extend(affected[index], addedMinimum, addedMaximum);
        else
            extend(affected[index], removedMinimum, removedMaximum);
    }

    if (removedMinimum)
        state->clearanceField.invalidate(*removedMinimum, *removedMaximum);
    if (addedMinimum)
        state->clearanceField.invalidate(*addedMinimum, *addedMaximum);
    if (!effectiveChanges.empty()) {
        state->clearanceField.updateOccupancy(effectiveChanges);
        std::vector<Int3> hierarchyChanges;
        hierarchyChanges.reserve(effectiveChanges.size());
        for (const auto& change : effectiveChanges)
            hierarchyChanges.push_back(change.first);
        updateHierarchy(*state, hierarchyChanges);
    }

    ++state->revision;
    return changeCount;
}

void VolumeMutation::rebuildHierarchy(Volume::State& state, Int3 dimensions) {
    state.hierarchy.rebuild(state.occupancyView(), dimensions);
    ++state.fullHierarchyRebuildCount;
    state.lastIncrementalHierarchyNodesTouched = 0;
}

void VolumeMutation::rebuildClearance(Volume::State& state) {
    state.clearanceField.rebuild(state.occupancyView());
}

void VolumeMutation::rebuildDerived(Volume::State& state, Int3 dimensions) {
    rebuildHierarchy(state, dimensions);
    rebuildClearance(state);
}

void VolumeMutation::updateHierarchy(Volume::State& state,
                                     std::span<const Int3> changedCoordinates) {
    if (changedCoordinates.empty())
        return;
    state.lastIncrementalHierarchyNodesTouched =
        state.hierarchy.update(changedCoordinates, state.occupancyView());
    ++state.incrementalHierarchyUpdateCount;
}

} // namespace beyond_the_stars::detail
