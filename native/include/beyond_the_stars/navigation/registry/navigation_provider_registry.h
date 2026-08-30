#pragma once

#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars {

class INavigationProvider;
class NavigationEventSink;

/// Thread-safe owner/lookup table for immutable navigation providers.
///
/// Registration returns generational handles so stale handles cannot resolve after slot reuse.
/// Resolved shared pointers keep providers alive independently of later unregistration.
class NavigationProviderRegistry final {
public:
    /// Constructs an empty registry and optionally publishes lifecycle events.
    explicit NavigationProviderRegistry(std::shared_ptr<NavigationEventSink> events = {});
    /// Releases all registered provider references.
    ~NavigationProviderRegistry();
    /// Transfers registry storage; existing handles remain associated with the moved-to instance.
    NavigationProviderRegistry(NavigationProviderRegistry&&) noexcept;
    /// Replaces this registry by move.
    NavigationProviderRegistry& operator=(NavigationProviderRegistry&&) noexcept;
    /// Registries have unique identity/storage and cannot be copied.
    NavigationProviderRegistry(const NavigationProviderRegistry&) = delete;
    NavigationProviderRegistry& operator=(const NavigationProviderRegistry&) = delete;

    /// Registers one non-null valid provider.
    /// @return A live handle, or nullopt when validation/allocation fails.
    [[nodiscard]] std::optional<NavigationProviderHandle>
    registerProvider(std::shared_ptr<const INavigationProvider> provider);
    /// Removes the provider if @p handle is live.
    [[nodiscard]] bool unregisterProvider(NavigationProviderHandle handle);
    /// Resolves a live handle and retains the provider, or returns null for stale/invalid handles.
    [[nodiscard]] std::shared_ptr<const INavigationProvider>
    resolve(NavigationProviderHandle handle) const;
    /// Tests whether @p handle currently resolves.
    [[nodiscard]] bool contains(NavigationProviderHandle handle) const;
    /// Returns current registered provider count.
    [[nodiscard]] std::size_t size() const;
    /// Unregisters every provider and invalidates all outstanding handles.
    void clear();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace beyond_the_stars
