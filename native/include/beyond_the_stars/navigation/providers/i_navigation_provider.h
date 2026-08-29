#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>

#include <memory>

namespace beyond_the_stars {

class Volume;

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
    explicit VolumeNavigationProvider(std::shared_ptr<const Volume> volume);

    [[nodiscard]] NavDomain domain() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] PathResult findPath(
        Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] const std::shared_ptr<const Volume>& volume() const noexcept {
        return volume_;
    }

private:
    std::shared_ptr<const Volume> volume_;
};

} // namespace beyond_the_stars
