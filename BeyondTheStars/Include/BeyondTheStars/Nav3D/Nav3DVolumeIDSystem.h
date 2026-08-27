#pragma once

#include <BeyondTheStars/Nav3D/Nav3DData.h>

#include <memory>
#include <shared_mutex>
#include <span>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars {

class Nav3DVolumeIDSystem final {
public:
    [[nodiscard]] bool registerVolume(const std::shared_ptr<Volume>& volume);
    [[nodiscard]] bool unregisterVolume(VolumeId id) noexcept;
    void clear() noexcept;

    [[nodiscard]] std::shared_ptr<Volume> findVolume(VolumeId id) const;
    [[nodiscard]] std::vector<VolumeId> loadedVolumeIds() const;
    [[nodiscard]] bool validateNoCollisions() const;
    [[nodiscard]] static bool validateNoCollisions(
        std::span<const std::shared_ptr<Volume>> volumes);

private:
    mutable std::shared_mutex mutex_;
    std::unordered_map<VolumeId, std::weak_ptr<Volume>> volumes_;
};

} // namespace beyond_the_stars
