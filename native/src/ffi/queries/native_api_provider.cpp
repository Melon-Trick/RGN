#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/plugins/plugin_navigation_provider.h>
#include <beyond_the_stars/engine/plugins/plugin_volume_view.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/ownership/retained_host_callback.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/inspection_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/native_volume_source.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_capabilities.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/incremental/navigation_provider_graph.h>
#include <beyond_the_stars/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
namespace {
class HostServiceProvider final : public INavigationProvider {
public:
    HostServiceProvider(
        std::shared_ptr<const INavigationProvider> base,
        std::shared_ptr<RetainedHostCallback<BtsNavigationProviderSettings>> callbacks)
        : base_(std::move(base)), callbacks_(std::move(callbacks)) {}
    NavDomain domain() const noexcept override {
        return base_->domain();
    }
    bool valid() const noexcept override {
        return base_->valid();
    }
    Aabb bounds() const noexcept override {
        return base_->bounds();
    }
    QueryCapabilities queryCapabilities() const noexcept override {
        return base_->queryCapabilities();
    }
    NavigationProviderGraphCapture
    captureRoutingGraph(const QueryOptions& options,
                        const NavigationIncrementalSettings& limits) const override {
        return base_->captureRoutingGraph(options, limits);
    }
    std::uint64_t revision() const noexcept override {
        return base_->revision();
    }
    std::optional<std::uint64_t> queryRevision() const noexcept override {
        return base_->queryRevision();
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        return base_->findPath(start, goal, options);
    }
    PathEstimate estimatePath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        return base_->estimatePath(start, goal, options);
    }
    NavigationInspection inspect(const InspectionSettings& settings) const override {
        const auto& host = callbacks_->descriptor();
        if (!host.inspect)
            return base_->inspect(settings);
        BtsInspectionSettings request = BTS_INSPECTION_SETTINGS_INIT;
        request.layers = settings.layers;
        request.maximum_primitives = settings.maximumPrimitives;
        request.maximum_work_items = settings.maximumWorkItems;
        request.maximum_scratch_bytes = settings.maximumScratchBytes;
        BtsNavigationInspection* result{};
        const auto status = host.inspect(host.user_data, &request, &result);
        const std::unique_ptr<BtsNavigationInspection> owner(result);
        if (status != BTS_NAVIGATION_SUCCESS || !owner)
            throw std::runtime_error("host inspection failed");
        const auto& value = owner->value;
        if (value.domain != domain() || value.primitives.size() > settings.maximumPrimitives
            || value.workItems > settings.maximumWorkItems)
            throw std::runtime_error("host inspection exceeds request or mismatches domain");
        for (const auto& primitive : value.primitives)
            if ((inspectionLayer(primitive.layer) & settings.layers) == 0)
                throw std::runtime_error("host inspection emitted an unrequested layer");
        return std::move(owner->value);
    }
    std::shared_ptr<const TrajectoryConstraint>
    captureMotionConstraint(const Path& path) const override {
        const auto& host = callbacks_->descriptor();
        if (!host.capture_constraint)
            return base_->captureMotionConstraint(path);
        const BtsNavigationPath borrowed{path};
        BtsRetainedConstraint* result{};
        const auto status = host.capture_constraint(host.user_data, &borrowed, &result);
        const std::unique_ptr<BtsRetainedConstraint> owner(result);
        if (status == BTS_NAVIGATION_NOT_SUPPORTED)
            return {};
        if (status != BTS_NAVIGATION_SUCCESS || !owner || !owner->value)
            throw std::runtime_error("host constraint capture failed");
        return owner->value;
    }

private:
    std::shared_ptr<const INavigationProvider> base_;
    std::shared_ptr<RetainedHostCallback<BtsNavigationProviderSettings>> callbacks_;
};
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_volume_capture_provider(
    const BtsNavigationVolume* volume, BtsNavigationProvider** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null volume");
    return protect([&]() -> BtsNavigationStatus {
        auto snapshot = volume->value->immutableSnapshot();
        if (!snapshot)
            return fail(BTS_NAVIGATION_OUT_OF_MEMORY, "volume capture failed");
        *output = new BtsNavigationProvider{
            std::make_shared<VolumeNavigationProvider>(std::move(snapshot))};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_volume_view(
    const BtsNavigationProvider* provider, BtsPluginVolumeView* output) {
    if (!provider || !provider->value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid volume view");
    const auto volume = providerVolume(provider);
    if (!volume)
        return fail(BTS_NAVIGATION_NOT_SUPPORTED, "provider does not expose a volume view");
    *output = plugin_detail::makeVolumeView(*volume);
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_provider_create(
    const BtsNavigationProviderSettings* settings, BtsNavigationProvider** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!validStructure(settings, offsetof(BtsNavigationProviderSettings, inspect))
        || !settings->descriptor || !validCallbackOwnership(*settings)
        || !validStructure(settings->descriptor,
                           offsetof(BtsPluginProviderDescriptor, query_capabilities))
        || (settings->descriptor->user_data && !settings->retain))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider settings or ownership");
    return protect([&]() -> BtsNavigationStatus {
        BtsNavigationProviderSettings copied = BTS_NAVIGATION_PROVIDER_SETTINGS_INIT;
        copied.descriptor = settings->descriptor;
        copied.user_data = settings->user_data;
        copied.retain = settings->retain;
        copied.release = settings->release;
        if (hasField(settings,
                     offsetof(BtsNavigationProviderSettings, inspect),
                     sizeof(settings->inspect)))
            copied.inspect = settings->inspect;
        if (hasField(settings,
                     offsetof(BtsNavigationProviderSettings, capture_constraint),
                     sizeof(settings->capture_constraint)))
            copied.capture_constraint = settings->capture_constraint;
        auto lifetime =
            std::make_shared<RetainedHostCallback<BtsNavigationProviderSettings>>(copied);
        auto value = plugin_detail::makeProvider(*settings->descriptor, lifetime);
        if (value && (copied.inspect || copied.capture_constraint))
            value = std::make_shared<HostServiceProvider>(std::move(value), std::move(lifetime));
        if (!value)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider descriptor");
        *output = new BtsNavigationProvider{std::move(value)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_provider_destroy(BtsNavigationProvider* provider) {
    delete provider;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_find_path(const BtsNavigationProvider* provider,
                                  const BtsNavigationPathQuery* query,
                                  BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null path output");
    *output = nullptr;
    if (!provider || !provider->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider query");
        // Retain across reentrant host code, including destruction of the originating handle.
        const auto owner = provider->value;
        return createPath(owner->findPath(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_add_provider(BtsNavigationEngine* engine,
                                   const BtsNavigationProvider* provider,
                                   BtsNavigationEngineRegionInfo* output) {
    if (!engine || !engine->value || !provider || !provider->value
        || !validStructure(output, engineRegionInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid provider registration");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = engine->value->registerProvider(provider->value);
        const auto status = convertEngineStatus(result.status);
        if (status != BTS_NAVIGATION_SUCCESS)
            return fail(status, result.message);
        output->handle = convertHandle(result.region);
        output->domain = result.domain.value();
        output->bounds = {convert(result.bounds.min), convert(result.bounds.max)};
        return BTS_NAVIGATION_SUCCESS;
    });
}
}
