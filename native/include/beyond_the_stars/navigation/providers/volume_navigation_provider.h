#pragma once

#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <memory>

namespace beyond_the_stars {

class Volume;

/// Adapts retained volumetric navigation data to the domain-neutral query contract.
/// The SVO adapter lives with navigation backends; Planning does not depend on this implementation.
class VolumeNavigationProvider final : public INavigationProvider {
public:
    [[nodiscard]] QueryCapabilities queryCapabilities() const noexcept override;
    /// Retains @p volume. A null volume creates an invalid provider.
    explicit VolumeNavigationProvider(std::shared_ptr<const Volume> volume);

    [[nodiscard]] NavDomain domain() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] std::uint64_t revision() const noexcept override;
    [[nodiscard]] std::optional<std::uint64_t> queryRevision() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] NavigationInspection
    inspect(const InspectionSettings& settings = {}) const override;
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;
    [[nodiscard]] NavigationProviderGraphCapture
    captureRoutingGraph(const QueryOptions& options,
                        const NavigationIncrementalSettings& limits) const override;
    [[nodiscard]] std::shared_ptr<const TrajectoryConstraint>
    captureMotionConstraint(const Path& path) const override;
    [[nodiscard]] const std::shared_ptr<const Volume>& volume() const noexcept {
        return volume_;
    }

private:
    std::shared_ptr<const Volume> volume_;
};

} // namespace beyond_the_stars
