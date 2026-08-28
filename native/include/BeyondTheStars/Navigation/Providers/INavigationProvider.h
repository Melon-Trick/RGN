#pragma once

#include <BeyondTheStars/Navigation/Pathfinding/Core/NavigationPathLibrary.h>

#include <memory>

namespace beyond_the_stars {

enum class NavDomain { volume, ground, surface, custom };

class INavigationProvider {
public:
    virtual ~INavigationProvider() = default;
    [[nodiscard]] virtual NavDomain domain() const noexcept = 0;
    [[nodiscard]] virtual bool valid() const noexcept = 0;
    [[nodiscard]] virtual Aabb bounds() const noexcept = 0;
    [[nodiscard]] virtual PathResult findPath(
        Vec3 start, Vec3 goal, const QueryOptions& options = {}) const = 0;
};

class VolumeNavigationProvider final : public INavigationProvider {
public:
    explicit VolumeNavigationProvider(std::shared_ptr<const Volume> volume)
        : volume_(std::move(volume)) {}

    [[nodiscard]] NavDomain domain() const noexcept override {
        return NavDomain::volume;
    }
    [[nodiscard]] bool valid() const noexcept override { return volume_ != nullptr; }
    [[nodiscard]] Aabb bounds() const noexcept override {
        return volume_ ? volume_->volumeBounds() : Aabb{};
    }
    [[nodiscard]] PathResult findPath(
        Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;

private:
    std::shared_ptr<const Volume> volume_;
};

} // namespace beyond_the_stars
