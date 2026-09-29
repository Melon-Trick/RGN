#pragma once

#include <beyond_the_stars/motion/models/navigation_motion_model.h>

#include <memory>
#include <vector>

namespace beyond_the_stars {

/// Thread-safe mapping from host-defined identifiers to immutable motion-model plugins.
/// Host validation and reference-release callbacks run outside the registry lock.
/// Unregister/clear publish removal before releasing ownership; a reentrant release
/// callback observes that state and may register new entries. As with other object
/// destruction, the owner must not reenter a registry whose own lifetime is ending.
class NavigationMotionModelRegistry final {
public:
    /// Constructs an empty registry.
    NavigationMotionModelRegistry();
    /// Releases all model references.
    ~NavigationMotionModelRegistry();
    /// Transfers registry storage and identity.
    NavigationMotionModelRegistry(NavigationMotionModelRegistry&&) noexcept;
    /// Replaces this registry by move.
    NavigationMotionModelRegistry& operator=(NavigationMotionModelRegistry&&) noexcept;
    /// Registries are unique and non-copyable.
    NavigationMotionModelRegistry(const NavigationMotionModelRegistry&) = delete;
    NavigationMotionModelRegistry& operator=(const NavigationMotionModelRegistry&) = delete;

    /// Registers @p model under a valid unused @p id.
    /// @return false for invalid/duplicate identifiers or a null model.
    bool registerModel(NavigationMotionModelId id,
                       std::shared_ptr<const INavigationMotionModel> model);
    /// Removes a model by identifier.
    bool unregisterModel(NavigationMotionModelId id);
    /// Returns a retained model, or null when no registration exists.
    [[nodiscard]] std::shared_ptr<const INavigationMotionModel>
    resolve(NavigationMotionModelId id) const;
    /// Returns registered identifiers in deterministic order.
    [[nodiscard]] std::vector<NavigationMotionModelId> ids() const;
    /// Removes every model registration.
    void clear();

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
