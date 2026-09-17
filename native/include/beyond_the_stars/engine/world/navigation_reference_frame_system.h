#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace beyond_the_stars {

/// Observable pose, velocity and generation of a moving navigation frame.
struct NavigationReferenceFrameState {
    NavigationReferenceFrameId id{};
    NavigationTransform transform{};
    Vec3 linearVelocity{};
    Vec3 angularVelocity{};
    std::uint64_t revision{};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationTransform predict(float seconds) const noexcept;
};

/// World-space provider façade over navigation data local to a moving platform.
class NavigationReferenceFrameProvider final : public INavigationProvider {
public:
    [[nodiscard]] QueryCapabilities queryCapabilities() const noexcept override;
    /// Retains @p localProvider and initializes the world transform and velocities.
    NavigationReferenceFrameProvider(NavigationReferenceFrameId id,
                                     std::shared_ptr<const INavigationProvider> localProvider,
                                     NavigationTransform transform,
                                     Vec3 linearVelocity = {},
                                     Vec3 angularVelocity = {});
    ~NavigationReferenceFrameProvider() override;
    NavigationReferenceFrameProvider(const NavigationReferenceFrameProvider&) = delete;
    NavigationReferenceFrameProvider& operator=(const NavigationReferenceFrameProvider&) = delete;
    NavigationReferenceFrameProvider(NavigationReferenceFrameProvider&&) noexcept;
    NavigationReferenceFrameProvider& operator=(NavigationReferenceFrameProvider&&) noexcept;

    [[nodiscard]] NavDomain domain() const noexcept override;
    [[nodiscard]] bool valid() const noexcept override;
    [[nodiscard]] Aabb bounds() const noexcept override;
    [[nodiscard]] std::uint64_t revision() const noexcept override;
    [[nodiscard]] std::optional<std::uint64_t> queryRevision() const noexcept override;
    [[nodiscard]] NavigationInspection
    inspect(const InspectionSettings& settings = {}) const override;
    [[nodiscard]] PathResult
    findPath(Vec3 start, Vec3 goal, const QueryOptions& options = {}) const override;

    [[nodiscard]] NavigationReferenceFrameState state() const noexcept;
    [[nodiscard]] NavigationTransform predict(float seconds) const noexcept;
    [[nodiscard]] bool pathCurrent(const Path& path) const noexcept;
    bool update(NavigationTransform transform, Vec3 linearVelocity = {}, Vec3 angularVelocity = {});

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

/// Registry and path-rebasing service for moving navigation reference frames.
class NavigationReferenceFrameSystem final {
public:
    NavigationReferenceFrameSystem();
    ~NavigationReferenceFrameSystem();
    NavigationReferenceFrameSystem(const NavigationReferenceFrameSystem&) = delete;
    NavigationReferenceFrameSystem& operator=(const NavigationReferenceFrameSystem&) = delete;
    NavigationReferenceFrameSystem(NavigationReferenceFrameSystem&&) noexcept;
    NavigationReferenceFrameSystem& operator=(NavigationReferenceFrameSystem&&) noexcept;

    [[nodiscard]] std::optional<NavigationReferenceFrameId>
    registerFrame(std::shared_ptr<const INavigationProvider> localProvider,
                  NavigationTransform transform = {},
                  Vec3 linearVelocity = {},
                  Vec3 angularVelocity = {});
    bool updateFrame(NavigationReferenceFrameId id,
                     NavigationTransform transform,
                     Vec3 linearVelocity = {},
                     Vec3 angularVelocity = {}) const;
    bool removeFrame(NavigationReferenceFrameId id);
    void clear();

    [[nodiscard]] std::shared_ptr<NavigationReferenceFrameProvider>
    provider(NavigationReferenceFrameId id) const;
    [[nodiscard]] std::optional<NavigationReferenceFrameState>
    frame(NavigationReferenceFrameId id) const;
    [[nodiscard]] std::vector<NavigationReferenceFrameState> frames() const;
    [[nodiscard]] bool pathCurrent(const Path& path) const;
    bool rebase(Path& path) const;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
