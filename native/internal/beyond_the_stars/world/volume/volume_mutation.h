#pragma once

#include <beyond_the_stars/world/volume/volume.h>

namespace beyond_the_stars::detail {

struct OccupancyDelta {
    struct StaticChange {
        Int3 coordinate{};
        bool occupied{};
    };

    struct DynamicChange {
        Int3 coordinate{};
        int delta{};
    };

    std::vector<StaticChange> staticChanges;
    std::vector<DynamicChange> dynamicChanges;
    bool rebuildDerivedState{};

    [[nodiscard]] std::size_t size() const noexcept {
        return staticChanges.size() + dynamicChanges.size();
    }
};

class VolumeMutation final {
public:
    // The caller owns exclusive access to the state, or the state has not yet
    // been published to another thread.
    // Fallible preparation never changes that state. Occupancy, hierarchy, clearance and
    // revision publish together; an exception leaves the previous generation retryable.
    [[nodiscard]] static std::size_t
    apply(std::shared_ptr<Volume::State>& state, Int3 dimensions, const OccupancyDelta& delta);

    static void rebuildHierarchy(Volume::State& state, Int3 dimensions);
    static void rebuildDerived(Volume::State& state, Int3 dimensions);

private:
    static void rebuildClearance(Volume::State& state);
    static void updateHierarchy(Volume::State& state, std::span<const Int3> changedCoordinates);
};

} // namespace beyond_the_stars::detail
