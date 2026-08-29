#pragma once

#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>

#include <cstddef>
#include <memory>
#include <optional>

namespace beyond_the_stars {

class INavigationProvider;
class NavigationEventSink;

class NavigationProviderRegistry final {
public:
    explicit NavigationProviderRegistry(
        std::shared_ptr<NavigationEventSink> events = {});
    ~NavigationProviderRegistry();
    NavigationProviderRegistry(NavigationProviderRegistry&&) noexcept;
    NavigationProviderRegistry& operator=(NavigationProviderRegistry&&) noexcept;
    NavigationProviderRegistry(const NavigationProviderRegistry&) = delete;
    NavigationProviderRegistry& operator=(const NavigationProviderRegistry&) = delete;

    [[nodiscard]] std::optional<NavigationProviderHandle> registerProvider(
        std::shared_ptr<const INavigationProvider> provider);
    [[nodiscard]] bool unregisterProvider(NavigationProviderHandle handle);
    [[nodiscard]] std::shared_ptr<const INavigationProvider> resolve(
        NavigationProviderHandle handle) const;
    [[nodiscard]] bool contains(NavigationProviderHandle handle) const;
    [[nodiscard]] std::size_t size() const;
    void clear();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace beyond_the_stars
