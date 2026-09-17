#include <beyond_the_stars/engine/plugins/plugin_descriptor.h>
#include <beyond_the_stars/engine/plugins/plugin_navigation_provider.h>
#include <beyond_the_stars/engine/plugins/plugin_path_query.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_capability_validation.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
namespace beyond_the_stars {
namespace {
constexpr auto providerDescriptorV1Size = offsetof(BtsPluginProviderDescriptor, query_capabilities);
using plugin_detail::validStructure;
Aabb convert(BtsAabb value) {
    return {{value.min.x, value.min.y, value.min.z}, {value.max.x, value.max.y, value.max.z}};
}
QueryCapabilities providerCapabilities(const BtsPluginProviderDescriptor& descriptor) noexcept {
    const auto& value = descriptor.query_capabilities;
    return {value.native_algorithms,
            value.adapted_algorithms,
            value.supported_features,
            value.adapted_features,
            value.unavailable_features};
}

// Copy only complete fields declared by the sender. In particular, an API 1.0/1.1 descriptor is
// smaller than our C type and cannot be copied by dereferencing the enlarged structure.
std::optional<BtsPluginProviderDescriptor>
copyProviderDescriptor(const BtsPluginProviderDescriptor& source) {
    BtsPluginProviderDescriptor result = BTS_PLUGIN_PROVIDER_DESCRIPTOR_INIT;
    result.name = source.name;
    result.domain = source.domain;
    result.bounds = source.bounds;
    result.user_data = source.user_data;
    result.plan = source.plan;
    if (source.struct_size >= offsetof(BtsPluginProviderDescriptor, query_capabilities)
                                  + sizeof(source.query_capabilities)) {
        const auto& capabilities = source.query_capabilities;
        if (capabilities.struct_size != 0 && !validStructure(&capabilities, sizeof(capabilities)))
            return std::nullopt;
        if (capabilities.struct_size != 0)
            result.query_capabilities = capabilities;
        if (!providerCapabilities(result).valid())
            return std::nullopt;
    }
    if (source.struct_size
        >= offsetof(BtsPluginProviderDescriptor, revision) + sizeof(source.revision))
        result.revision = source.revision;
    if (source.struct_size >= offsetof(BtsPluginProviderDescriptor, checked_revision)
                                  + sizeof(source.checked_revision))
        result.checked_revision = source.checked_revision;
    if (source.struct_size
        >= offsetof(BtsPluginProviderDescriptor, query_services) + sizeof(source.query_services))
        result.query_services = source.query_services;
    if ((result.query_services & ~BTS_PLUGIN_QUERY_SERVICE_FEATURES) != 0)
        return std::nullopt;
    return result;
}

class PluginProvider final : public INavigationProvider {
public:
    PluginProvider(BtsPluginProviderDescriptor descriptor, std::shared_ptr<const void> lifetime)
        : descriptor_(descriptor), bounds_(convert(descriptor.bounds)),
          domain_(NavDomain::fromValue(descriptor.domain)), lifetime_(std::move(lifetime)),
          name_(descriptor.name.data, static_cast<std::size_t>(descriptor.name.size)) {
        descriptor_.name = {name_.data(), name_.size()};
    }

    NavDomain domain() const noexcept override {
        return domain_;
    }
    bool valid() const noexcept override {
        return descriptor_.plan && domain_.valid() && bounds_.valid();
    }
    Aabb bounds() const noexcept override {
        return bounds_;
    }
    QueryCapabilities queryCapabilities() const noexcept override {
        return providerCapabilities(descriptor_);
    }
    std::uint64_t revision() const noexcept override {
        return readRevision().value_or(0);
    }
    std::optional<std::uint64_t> queryRevision() const noexcept override {
        return readRevision();
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        const auto capabilities = queryCapabilities();
        if (capabilities.support(options.search.algorithm) == QueryFeatureSupport::unavailable
            || query_detail::unsupportedRequestedFeatures(capabilities, options) != 0
            || (options.policies.generic
                && capabilities.support(QueryFeature::genericPolicy)
                       == QueryFeatureSupport::unavailable))
            return {PathStatus::invalidRequest,
                    {},
                    "plugin provider does not support requested options"};
        const auto before = readRevision();
        if (!before)
            return {PathStatus::invalidRequest, {}, "plugin provider revision failed"};
        BtsPluginPlannerDescriptor planner{sizeof(BtsPluginPlannerDescriptor),
                                           BTS_PLUGIN_STRUCT_VERSION_1,
                                           descriptor_.name,
                                           descriptor_.user_data,
                                           descriptor_.plan,
                                           descriptor_.query_services};
        auto result = plugin_detail::invokePlanner(planner, nullptr, start, goal, options);
        const auto after = readRevision();
        if (!after)
            return {PathStatus::invalidRequest, {}, "plugin provider revision failed"};
        if (before != after)
            return {PathStatus::staleVolume, {}, "plugin provider changed during the query"};
        return result;
    }

private:
    std::optional<std::uint64_t> readRevision() const noexcept {
        try {
            if (descriptor_.checked_revision) {
                std::uint64_t value{};
                if (descriptor_.checked_revision(descriptor_.user_data, &value)
                    != BTS_PLUGIN_SUCCESS)
                    return std::nullopt;
                return value;
            }
            return descriptor_.revision ? descriptor_.revision(descriptor_.user_data) : 0;
        } catch (...) {
            return std::nullopt;
        }
    }
    BtsPluginProviderDescriptor descriptor_{};
    Aabb bounds_{};
    NavDomain domain_;
    std::shared_ptr<const void> lifetime_;
    std::string name_;
};

} // namespace
std::shared_ptr<const INavigationProvider>
plugin_detail::makeProvider(const BtsPluginProviderDescriptor& descriptor,
                            std::shared_ptr<const void> lifetime) {
    if (!validStructure(&descriptor, providerDescriptorV1Size) || !descriptor.plan
        || descriptor.domain == 0 || !convert(descriptor.bounds).valid()
        || !plugin_detail::copyString(descriptor.name))
        return {};
    const auto copied = copyProviderDescriptor(descriptor);
    return copied ? std::make_shared<PluginProvider>(*copied, std::move(lifetime)) : nullptr;
}
} // namespace beyond_the_stars
