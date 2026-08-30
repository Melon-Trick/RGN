#include <beyond_the_stars/navigation/events/navigation_event_stream.h>
#include <beyond_the_stars/navigation/providers/i_navigation_provider.h>
#include <beyond_the_stars/navigation/registry/navigation_provider_registry.h>
#include <beyond_the_stars/navigation/registry/navigation_registry_handles.h>
#include <beyond_the_stars/navigation/registry/registry_event_emitter.h>
#include <beyond_the_stars/navigation/registry/slot_registry.h>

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
    const auto handle = impl_->entries.insert(std::move(provider));
    if (handle)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::provider,
                                           NavigationRegistryEventPhase::registered,
                                           *handle);
    return handle;
}

bool NavigationProviderRegistry::unregisterProvider(NavigationProviderHandle handle) {
    const bool removed = impl_->entries.erase(handle);
    if (removed)
        registry_detail::emitRegistryEvent(impl_->events,
                                           NavigationRegistryKind::provider,
                                           NavigationRegistryEventPhase::unregistered,
                                           handle);
    return removed;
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
    const bool hadEntries = impl_->entries.size() != 0;
    impl_->entries.clear();
    if (hadEntries)
        registry_detail::emitRegistryCleared(impl_->events, NavigationRegistryKind::provider);
}

} // namespace beyond_the_stars
