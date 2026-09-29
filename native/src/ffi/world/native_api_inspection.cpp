#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/ground/ground_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/inspection_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/navigation_inspection.h>
#include <beyond_the_stars/navigation/providers/volume_navigation_provider.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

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
bts_navigation_inspection_create(const BtsInspectionInfo* info,
                                 const BtsInspectionPrimitive* primitives,
                                 uint64_t count,
                                 BtsNavigationInspection** output) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null inspection output");
    *output = nullptr;
    if (!validStructure(info, sizeof(*info))
        || info->status > static_cast<uint32_t>(InspectionStatus::budgetExceeded)
        || (info->supported_layers & ~allInspectionLayers) != 0
        || (info->available_layers & ~info->supported_layers) != 0
        || (info->truncated_layers & ~info->available_layers) != 0 || count != info->primitive_count
        || count > std::numeric_limits<std::size_t>::max() / sizeof(InspectionPrimitive)
        || info->work_items > std::numeric_limits<std::size_t>::max() || (count && !primitives))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid host inspection metadata");
    return protect([&]() -> BtsNavigationStatus {
        auto result = std::make_unique<BtsNavigationInspection>();
        auto& value = result->value;
        value.status = static_cast<InspectionStatus>(info->status);
        value.domain = NavDomain::fromValue(info->domain);
        value.source = info->source;
        value.revision = info->revision;
        value.referenceFrame = info->reference_frame;
        value.frameRevision = info->frame_revision;
        value.supported = info->supported_layers;
        value.available = info->available_layers;
        value.truncated = info->truncated_layers;
        value.workItems = static_cast<std::size_t>(info->work_items);
        for (std::size_t i = 0; i < count; ++i) {
            const auto& p = primitives[i];
            if (!validStructure(&p, sizeof(p)) || p.reserved
                || p.kind > static_cast<uint32_t>(InspectionPrimitiveKind::box) || p.layer == 0
                || (p.layer & (p.layer - 1)) != 0 || (p.layer & value.available) != p.layer)
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid host inspection primitive");
            InspectionPrimitive primitive;
            primitive.kind = static_cast<InspectionPrimitiveKind>(p.kind);
            primitive.layer = static_cast<InspectionLayer>(p.layer);
            primitive.source = p.source;
            primitive.reference = p.reference;
            primitive.region = p.region;
            for (std::size_t v = 0; v < inspectionPointCount(primitive.kind); ++v) {
                primitive.points[v] = convert(p.points[v]);
                if (!primitive.points[v].finite())
                    return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid host inspection vertex");
            }
            value.primitives.push_back(primitive);
        }
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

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
