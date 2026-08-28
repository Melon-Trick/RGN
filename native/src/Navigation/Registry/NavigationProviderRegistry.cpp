#include <BeyondTheStars/Navigation/Registry/NavigationProviderRegistry.h>

#include <BeyondTheStars/Navigation/Providers/INavigationProvider.h>
#include <BeyondTheStars/Navigation/Registry/SlotRegistry.h>

#include <utility>

namespace beyond_the_stars {

struct NavigationProviderRegistry::Impl {
    registry_detail::SlotRegistry<
        std::shared_ptr<const INavigationProvider>, NavigationProviderHandle>
        entries;
};

NavigationProviderRegistry::NavigationProviderRegistry()
    : impl_(std::make_unique<Impl>()) {}

NavigationProviderRegistry::~NavigationProviderRegistry() = default;
NavigationProviderRegistry::NavigationProviderRegistry(
    NavigationProviderRegistry&&) noexcept = default;
NavigationProviderRegistry& NavigationProviderRegistry::operator=(
    NavigationProviderRegistry&&) noexcept = default;

std::optional<NavigationProviderHandle>
NavigationProviderRegistry::registerProvider(
    std::shared_ptr<const INavigationProvider> provider) {
    if (!provider || !provider->valid() || !provider->bounds().valid() ||
        domainBit(provider->domain()) == 0)
        return std::nullopt;
    return impl_->entries.insert(std::move(provider));
}

bool NavigationProviderRegistry::unregisterProvider(
    NavigationProviderHandle handle) {
    return impl_->entries.erase(handle);
}

std::shared_ptr<const INavigationProvider> NavigationProviderRegistry::resolve(
    NavigationProviderHandle handle) const {
    const auto resolved = impl_->entries.resolve(handle);
    return resolved ? *resolved : nullptr;
}

bool NavigationProviderRegistry::contains(
    NavigationProviderHandle handle) const {
    return impl_->entries.contains(handle);
}

std::size_t NavigationProviderRegistry::size() const {
    return impl_->entries.size();
}

void NavigationProviderRegistry::clear() {
    impl_->entries.clear();
}

} // namespace beyond_the_stars
