#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/plugins/plugin_navigation_provider.h>
#include <rgn/engine/plugins/plugin_volume_view.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/native_api_engine_shared.h>
#include <rgn/ffi/framework/ownership/retained_host_callback.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/inspection_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/native_volume_source.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_inspection.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/providers/volume_navigation_provider.h>
#include <rgn/planning/core/i_navigation_provider.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_capabilities.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_provider_graph.h>
#include <rgn/plugin_api.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <utility>

using namespace rgn;
using namespace rgn::ffi_detail;
namespace {
class HostServiceProvider final : public INavigationProvider {
public:
    HostServiceProvider(
        std::shared_ptr<const INavigationProvider> base,
        std::shared_ptr<RetainedHostCallback<RgnNavigationProviderSettings>> callbacks)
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
        RgnInspectionSettings request = RGN_INSPECTION_SETTINGS_INIT;
        request.layers = settings.layers;
        request.maximum_primitives = settings.maximumPrimitives;
        request.maximum_work_items = settings.maximumWorkItems;
        request.maximum_scratch_bytes = settings.maximumScratchBytes;
        RgnNavigationInspection* result{};
        const auto status = host.inspect(host.user_data, &request, &result);
        const std::unique_ptr<RgnNavigationInspection> owner(result);
        if (status != RGN_NAVIGATION_SUCCESS || !owner)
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
        const RgnNavigationPath borrowed{path};
        RgnRetainedConstraint* result{};
        const auto status = host.capture_constraint(host.user_data, &borrowed, &result);
        const std::unique_ptr<RgnRetainedConstraint> owner(result);
        if (status == RGN_NAVIGATION_NOT_SUPPORTED)
            return {};
        if (status != RGN_NAVIGATION_SUCCESS || !owner || !owner->value)
            throw std::runtime_error("host constraint capture failed");
        return owner->value;
    }

private:
    std::shared_ptr<const INavigationProvider> base_;
    std::shared_ptr<RetainedHostCallback<RgnNavigationProviderSettings>> callbacks_;
};
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_volume_capture_provider(
    const RgnNavigationVolume* volume, RgnNavigationProvider** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!volume || !volume->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null volume");
    return protect([&]() -> RgnNavigationStatus {
        auto snapshot = volume->value->immutableSnapshot();
        if (!snapshot)
            return fail(RGN_NAVIGATION_OUT_OF_MEMORY, "volume capture failed");
        *output = new RgnNavigationProvider{
            std::make_shared<VolumeNavigationProvider>(std::move(snapshot))};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_volume_view(
    const RgnNavigationProvider* provider, RgnPluginVolumeView* output) {
    if (!provider || !provider->value || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid volume view");
    const auto volume = providerVolume(provider);
    if (!volume)
        return fail(RGN_NAVIGATION_NOT_SUPPORTED, "provider does not expose a volume view");
    *output = plugin_detail::makeVolumeView(*volume);
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_provider_create(
    const RgnNavigationProviderSettings* settings, RgnNavigationProvider** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!validStructure(settings, offsetof(RgnNavigationProviderSettings, inspect))
        || !settings->descriptor || !validCallbackOwnership(*settings)
        || !validStructure(settings->descriptor,
                           offsetof(RgnPluginProviderDescriptor, query_capabilities))
        || (settings->descriptor->user_data && !settings->retain))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid provider settings or ownership");
    return protect([&]() -> RgnNavigationStatus {
        RgnNavigationProviderSettings copied = RGN_NAVIGATION_PROVIDER_SETTINGS_INIT;
        copied.descriptor = settings->descriptor;
        copied.user_data = settings->user_data;
        copied.retain = settings->retain;
        copied.release = settings->release;
        if (hasField(settings,
                     offsetof(RgnNavigationProviderSettings, inspect),
                     sizeof(settings->inspect)))
            copied.inspect = settings->inspect;
        if (hasField(settings,
                     offsetof(RgnNavigationProviderSettings, capture_constraint),
                     sizeof(settings->capture_constraint)))
            copied.capture_constraint = settings->capture_constraint;
        auto lifetime =
            std::make_shared<RetainedHostCallback<RgnNavigationProviderSettings>>(copied);
        auto value = plugin_detail::makeProvider(*settings->descriptor, lifetime);
        if (value && (copied.inspect || copied.capture_constraint))
            value = std::make_shared<HostServiceProvider>(std::move(value), std::move(lifetime));
        if (!value)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid provider descriptor");
        *output = new RgnNavigationProvider{std::move(value)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
void RGN_NATIVE_CALL rgn_navigation_provider_destroy(RgnNavigationProvider* provider) {
    delete provider;
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_provider_find_path(const RgnNavigationProvider* provider,
                                  const RgnNavigationPathQuery* query,
                                  RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null path output");
    *output = nullptr;
    if (!provider || !provider->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null provider");
    return protect([&]() -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid provider query");
        // Retain across reentrant host code, including destruction of the originating handle.
        const auto owner = provider->value;
        return createPath(owner->findPath(convert(query->start), convert(query->goal), *options),
                          output);
    });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_engine_add_provider(RgnNavigationEngine* engine,
                                   const RgnNavigationProvider* provider,
                                   RgnNavigationEngineRegionInfo* output) {
    if (!engine || !engine->value || !provider || !provider->value
        || !validStructure(output, engineRegionInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid provider registration");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = engine->value->registerProvider(provider->value);
        const auto status = convertEngineStatus(result.status);
        if (status != RGN_NAVIGATION_SUCCESS)
            return fail(status, result.message);
        output->handle = convertHandle(result.region);
        output->domain = result.domain.value();
        output->bounds = {convert(result.bounds.min), convert(result.bounds.max)};
        return RGN_NAVIGATION_SUCCESS;
    });
}
}
