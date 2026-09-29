#include <beyond_the_stars/engine/registry/navigation_motion_model_registry.h>
#include <beyond_the_stars/motion/models/navigation_motion_model.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace beyond_the_stars {
struct NavigationMotionModelRegistry::Implementation {
    mutable std::shared_mutex mutex;
    std::unordered_map<std::uint64_t, std::shared_ptr<const INavigationMotionModel>> models;
};
NavigationMotionModelRegistry::NavigationMotionModelRegistry()
    : implementation_(std::make_unique<Implementation>()) {}
NavigationMotionModelRegistry::~NavigationMotionModelRegistry() = default;
NavigationMotionModelRegistry::NavigationMotionModelRegistry(
    NavigationMotionModelRegistry&&) noexcept = default;
NavigationMotionModelRegistry&
NavigationMotionModelRegistry::operator=(NavigationMotionModelRegistry&&) noexcept = default;
bool NavigationMotionModelRegistry::registerModel(
    NavigationMotionModelId id, std::shared_ptr<const INavigationMotionModel> model) {
    if (!implementation_ || !id.valid() || !model || !model->valid())
        return false;
    std::unique_lock lock(implementation_->mutex);
    return implementation_->models.try_emplace(id.value(), model).second;
}
bool NavigationMotionModelRegistry::unregisterModel(NavigationMotionModelId id) {
    if (!implementation_)
        return false;
    // The final host reference may run a reentrant deleter. Publish removal under
    // the lock, then release ownership only after readers/writers can enter again.
    decltype(implementation_->models)::node_type retired;
    {
        std::unique_lock lock(implementation_->mutex);
        retired = implementation_->models.extract(id.value());
    }
    return !retired.empty();
}
std::shared_ptr<const INavigationMotionModel>
NavigationMotionModelRegistry::resolve(NavigationMotionModelId id) const {
    if (!implementation_)
        return {};
    std::shared_lock lock(implementation_->mutex);
    const auto found = implementation_->models.find(id.value());
    return found == implementation_->models.end() ? nullptr : found->second;
}
std::vector<NavigationMotionModelId> NavigationMotionModelRegistry::ids() const {
    std::vector<NavigationMotionModelId> result;
    if (!implementation_)
        return result;
    std::shared_lock lock(implementation_->mutex);
    result.reserve(implementation_->models.size());
    for (const auto& [id, model] : implementation_->models) {
        (void)model;
        result.push_back(NavigationMotionModelId::fromValue(id));
    }
    std::ranges::sort(result);
    return result;
}
void NavigationMotionModelRegistry::clear() {
    if (!implementation_)
        return;
    decltype(implementation_->models) retired;
    {
        std::unique_lock lock(implementation_->mutex);
        retired.swap(implementation_->models);
    }
}
} // namespace beyond_the_stars
