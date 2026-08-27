#pragma once

#include <BeyondTheStars/Nav3D/Nav3DData.h>

#include <memory>
#include <unordered_set>
#include <vector>

namespace beyond_the_stars {

class Nav3DDynamicOcclusion final {
public:
    explicit Nav3DDynamicOcclusion(std::shared_ptr<Volume> volume);
    ~Nav3DDynamicOcclusion();
    Nav3DDynamicOcclusion(const Nav3DDynamicOcclusion&) = delete;
    Nav3DDynamicOcclusion& operator=(const Nav3DDynamicOcclusion&) = delete;
    Nav3DDynamicOcclusion(Nav3DDynamicOcclusion&& other) noexcept;
    Nav3DDynamicOcclusion& operator=(Nav3DDynamicOcclusion&& other) noexcept;

    [[nodiscard]] bool valid() const noexcept { return volume_ != nullptr; }
    [[nodiscard]] VolumeId volumeId() const noexcept { return volume_ ? volume_->id() : 0; }
    [[nodiscard]] const std::unordered_set<Int3, Int3Hash>& voxels() const noexcept {
        return voxels_;
    }
    [[nodiscard]] bool update(std::vector<Int3> occupiedVoxels);
    [[nodiscard]] bool clear() noexcept;

private:
    std::shared_ptr<Volume> volume_;
    std::unordered_set<Int3, Int3Hash> voxels_;
};

} // namespace beyond_the_stars
