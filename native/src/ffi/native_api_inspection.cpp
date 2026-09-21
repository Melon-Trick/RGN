#include <beyond_the_stars/ffi/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>

#include <limits>
#include <memory>
#include <optional>
#include <utility>

struct BtsNavigationInspection {
    beyond_the_stars::NavigationInspection value;
};

namespace beyond_the_stars::ffi_detail {
namespace {

template <typename Capture>
BtsNavigationStatus captureInspection(const BtsInspectionSettings* settings,
                                      BtsNavigationInspection** output,
                                      Capture&& capture) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "inspection output is null");
    *output = nullptr;
    if (!validStructure(settings, offsetof(BtsInspectionSettings, maximum_work_items))
        || settings->reserved != 0
        || settings->maximum_primitives > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid inspection settings");
    InspectionSettings request{settings->layers,
                               static_cast<std::size_t>(settings->maximum_primitives)};
    if (hasField(settings,
                 offsetof(BtsInspectionSettings, maximum_work_items),
                 sizeof(settings->maximum_work_items))) {
        if (settings->maximum_work_items > std::numeric_limits<std::size_t>::max())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "inspection work limit overflow");
        request.maximumWorkItems = static_cast<std::size_t>(settings->maximum_work_items);
    }
    if (hasField(settings,
                 offsetof(BtsInspectionSettings, maximum_scratch_bytes),
                 sizeof(settings->maximum_scratch_bytes))) {
        if (settings->maximum_scratch_bytes > std::numeric_limits<std::size_t>::max())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "inspection scratch limit overflow");
        request.maximumScratchBytes = static_cast<std::size_t>(settings->maximum_scratch_bytes);
    }
    if (!request.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "unknown inspection layers");
    return protect([&]() -> BtsNavigationStatus {
        auto captured = capture(request);
        if (!captured)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid or stale inspection source");
        auto result = std::make_unique<BtsNavigationInspection>();
        result->value = std::move(*captured);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

} // namespace
} // namespace beyond_the_stars::ffi_detail

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_provider_inspect(const BtsNavigationProvider* provider,
                                const BtsInspectionSettings* settings,
                                BtsNavigationInspection** output) {
    using namespace beyond_the_stars;
    return ffi_detail::captureInspection(
        settings, output, [&](const auto& request) -> std::optional<NavigationInspection> {
            if (!provider || !provider->value)
                return std::nullopt;
            const auto owner = provider->value;
            return owner->inspect(request);
        });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_volume_inspect(const BtsNavigationVolume* volume,
                              const BtsInspectionSettings* settings,
                              BtsNavigationInspection** output) {
    using namespace beyond_the_stars;
    return ffi_detail::captureInspection(
        settings, output, [&](const auto& request) -> std::optional<NavigationInspection> {
            if (!volume || !volume->value)
                return std::nullopt;
            return VolumeNavigationProvider(volume->value).inspect(request);
        });
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_ground_navigation_inspect(const BtsGroundNavigation* ground,
                              const BtsInspectionSettings* settings,
                              BtsNavigationInspection** output) {
    using namespace beyond_the_stars;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    return ffi_detail::captureInspection(
        settings, output, [&](const auto& request) -> std::optional<NavigationInspection> {
            return ground && ground->value ? std::optional{ground->value->inspect(request)}
                                           : std::nullopt;
        });
#else
    (void)ground;
    (void)settings;
    if (output)
        *output = nullptr;
    return ffi_detail::fail(BTS_NAVIGATION_NOT_SUPPORTED, "Ground is not enabled in this build");
#endif
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_inspect(const BtsNavigationEngine* engine,
                              const BtsNavigationEngineHandle* region,
                              const BtsInspectionSettings* settings,
                              BtsNavigationInspection** output) {
    using namespace beyond_the_stars;
    return ffi_detail::captureInspection(
        settings, output, [&](const auto& request) -> std::optional<NavigationInspection> {
            if (!engine || !engine->value || !region)
                return std::nullopt;
            return engine->value->inspect(ffi_detail::regionHandle(*region), request);
        });
}

void BTS_NATIVE_CALL bts_navigation_inspection_destroy(BtsNavigationInspection* snapshot) {
    delete snapshot;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_inspection_get_info(
    const BtsNavigationInspection* snapshot, BtsInspectionInfo* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!snapshot || !validStructure(output, offsetof(BtsInspectionInfo, work_items)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid inspection info request");
    const auto& value = snapshot->value;
    output->status = static_cast<std::uint32_t>(value.status);
    output->supported_layers = value.supported;
    output->available_layers = value.available;
    output->truncated_layers = value.truncated;
    output->domain = value.domain.value();
    output->source = value.source;
    output->revision = value.revision;
    output->reference_frame = value.referenceFrame;
    output->frame_revision = value.frameRevision;
    output->primitive_count = value.primitives.size();
    if (hasField(output, offsetof(BtsInspectionInfo, work_items), sizeof(output->work_items)))
        output->work_items = value.workItems;
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_inspection_get_primitive(
    const BtsNavigationInspection* snapshot, uint64_t index, BtsInspectionPrimitive* output) {
    using namespace beyond_the_stars::ffi_detail;
    if (!snapshot || !validStructure(output, sizeof(BtsInspectionPrimitive))
        || index >= snapshot->value.primitives.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid inspection primitive request");
    const auto& value = snapshot->value.primitives[static_cast<std::size_t>(index)];
    output->kind = static_cast<std::uint32_t>(value.kind);
    output->layer = static_cast<std::uint32_t>(value.layer);
    output->reference = value.reference;
    output->source = value.source;
    output->region = value.region;
    output->reserved = 0;
    for (std::size_t i = 0; i < value.points.size(); ++i)
        output->points[i] = convert(value.points[i]);
    return BTS_NAVIGATION_SUCCESS;
}

} // extern "C"
