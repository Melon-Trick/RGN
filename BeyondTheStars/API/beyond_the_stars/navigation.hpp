#pragma once

#include <beyond_the_stars/pathfinding.hpp>

#include <memory>
#include <shared_mutex>
#include <vector>

namespace beyond_the_stars {

struct NavigationQuery {
    Vec3 start{};
    Vec3 goal{};
    QueryOptions pathfinding{};
    float maximumInterVolumeGap{};
};

class NavigationSystem final {
public:
    bool addVolume(std::shared_ptr<Volume> volume);
    bool removeVolume(VolumeId id);
    void clear();
    [[nodiscard]] std::shared_ptr<Volume> volume(VolumeId id) const;
    [[nodiscard]] std::shared_ptr<Volume> volumeAt(Vec3 position) const;
    [[nodiscard]] std::vector<VolumeId> volumeIds() const;
    [[nodiscard]] PathResult findPath(const NavigationQuery& query) const;

private:
    mutable std::shared_mutex mutex_;
    std::vector<std::shared_ptr<Volume>> volumes_;
};

} // namespace beyond_the_stars
