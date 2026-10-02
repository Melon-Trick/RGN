#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/planning/post_processing/navigation_path_post_processor.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
using namespace rgn;
using namespace rgn::ffi_detail;
namespace {
template <class Operation>
RgnNavigationStatus withSource(const RgnSpatialQueries* source,
                               const RgnNavigationPathQuery* query,
                               Operation&& operation) {
    if (!source || !source->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid post-process source");
    return protect([&]() -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid post-process query");
        const auto owner = source->value;
        return operation(*owner, *options);
    });
}
} // namespace
extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_evaluate_segment(const RgnSpatialQueries* source,
                                        const RgnNavigationPathQuery* query,
                                        RgnSegmentEvaluation* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid segment output");
    return withSource(
        source, query, [&](const auto& volume, const auto& options) -> RgnNavigationStatus {
            const auto result = NavigationPathPostProcessor::evaluateSegment(
                volume, convert(query->start), convert(query->goal), options);
            RgnSegmentEvaluation converted = RGN_SEGMENT_EVALUATION_INIT;
            converted.valid = result.valid ? 1 : 0;
            converted.cost = result.cost;
            converted.minimum_clearance = result.minimumClearance;
            converted.validation_samples = result.validationSamples;
            *output = converted;
            return RGN_NAVIGATION_SUCCESS;
        });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_validate_path(const RgnSpatialQueries* source,
                                     const RgnNavigationPath* path,
                                     const RgnNavigationPathQuery* query,
                                     RgnPathValidation* output) {
    if (!path || !validStructure(output, sizeof(*output)))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid validation request");
    return withSource(
        source, query, [&](const auto& volume, const auto& options) -> RgnNavigationStatus {
            std::size_t samples{};
            const bool valid =
                NavigationPathPostProcessor::validate(path->value, volume, options, &samples);
            RgnPathValidation converted = RGN_PATH_VALIDATION_INIT;
            converted.valid = valid ? 1 : 0;
            converted.validation_samples = samples;
            *output = converted;
            return RGN_NAVIGATION_SUCCESS;
        });
}
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_spatial_process_path(const RgnSpatialQueries* source,
                                    const RgnNavigationPath* path,
                                    const RgnNavigationPathQuery* query,
                                    RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null processed path output");
    *output = nullptr;
    if (!path)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null input path");
    return withSource(
        source, query, [&](const auto& volume, const auto& options) -> RgnNavigationStatus {
            auto result = std::make_unique<RgnNavigationPath>(*path);
            if (!NavigationPathPostProcessor::process(result->value, volume, options))
                return fail(RGN_NAVIGATION_NOT_READY,
                            "single-Volume post-processing refused this path");
            *output = result.release();
            return RGN_NAVIGATION_SUCCESS;
        });
}
}
