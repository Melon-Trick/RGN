#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/registry/navigation_provider_registry.h>
#include <beyond_the_stars/engine/registry/navigation_registry_handles.h>
#include <beyond_the_stars/engine/registry/registry_event_emitter.h>
#include <beyond_the_stars/framework/registry/slot_registry.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

namespace beyond_the_stars {

struct NavigationProviderRegistry::Impl {
    explicit Impl(std::shared_ptr<NavigationEventSink> selectedEvents)
        : events(std::move(selectedEvents)) {}

    registry_detail::SlotRegistry<std::shared_ptr<const INavigationProvider>,
                                  NavigationProviderHandle>
        entries;
    std::shared_ptr<NavigationEventSink> events;
};

NavigationProviderRegistry::NavigationProviderRegistry(std::shared_ptr<NavigationEventSink> events)
    : impl_(std::make_unique<Impl>(std::move(events))) {}

NavigationProviderRegistry::~NavigationProviderRegistry() = default;
NavigationProviderRegistry::NavigationProviderRegistry(NavigationProviderRegistry&&) noexcept =
    default;
NavigationProviderRegistry&
NavigationProviderRegistry::operator=(NavigationProviderRegistry&&) noexcept = default;

std::optional<NavigationProviderHandle>
NavigationProviderRegistry::registerProvider(std::shared_ptr<const INavigationProvider> provider) {
    if (!provider || !provider->valid() || !provider->bounds().valid()
        || !provider->domain().valid())
        return std::nullopt;
    return registry_detail::insertAndNotify(
        impl_->entries, impl_->events, NavigationRegistryKind::provider, std::move(provider));
}

bool NavigationProviderRegistry::unregisterProvider(NavigationProviderHandle handle) {
    return registry_detail::eraseAndNotify(
        impl_->entries, impl_->events, NavigationRegistryKind::provider, handle);
}

std::shared_ptr<const INavigationProvider>
NavigationProviderRegistry::resolve(NavigationProviderHandle handle) const {
    const auto resolved = impl_->entries.resolve(handle);
    return resolved ? *resolved : nullptr;
}

bool NavigationProviderRegistry::contains(NavigationProviderHandle handle) const {
    return impl_->entries.contains(handle);
}

std::size_t NavigationProviderRegistry::size() const {
    return impl_->entries.size();
}

void NavigationProviderRegistry::clear() {
    registry_detail::clearAndNotify(
        impl_->entries, impl_->events, NavigationRegistryKind::provider);
}

} // namespace beyond_the_stars
