#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/post_processing/navigation_path_post_processor.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <string_view>
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;
namespace {
template <class Operation>
BtsNavigationStatus withSource(const BtsSpatialQueries* source,
                               const BtsNavigationPathQuery* query,
                               Operation&& operation) {
    if (!source || !source->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid post-process source");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid post-process query");
        const auto owner = source->value;
        return operation(*owner, *options);
    });
}
} // namespace
extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_evaluate_segment(const BtsSpatialQueries* source,
                                        const BtsNavigationPathQuery* query,
                                        BtsSegmentEvaluation* output) {
    if (!validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid segment output");
    return withSource(
        source, query, [&](const auto& volume, const auto& options) -> BtsNavigationStatus {
            const auto result = NavigationPathPostProcessor::evaluateSegment(
                volume, convert(query->start), convert(query->goal), options);
            BtsSegmentEvaluation converted = BTS_SEGMENT_EVALUATION_INIT;
            converted.valid = result.valid ? 1 : 0;
            converted.cost = result.cost;
            converted.minimum_clearance = result.minimumClearance;
            converted.validation_samples = result.validationSamples;
            *output = converted;
            return BTS_NAVIGATION_SUCCESS;
        });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_validate_path(const BtsSpatialQueries* source,
                                     const BtsNavigationPath* path,
                                     const BtsNavigationPathQuery* query,
                                     BtsPathValidation* output) {
    if (!path || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid validation request");
    return withSource(
        source, query, [&](const auto& volume, const auto& options) -> BtsNavigationStatus {
            std::size_t samples{};
            const bool valid =
                NavigationPathPostProcessor::validate(path->value, volume, options, &samples);
            BtsPathValidation converted = BTS_PATH_VALIDATION_INIT;
            converted.valid = valid ? 1 : 0;
            converted.validation_samples = samples;
            *output = converted;
            return BTS_NAVIGATION_SUCCESS;
        });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_spatial_process_path(const BtsSpatialQueries* source,
                                    const BtsNavigationPath* path,
                                    const BtsNavigationPathQuery* query,
                                    BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null processed path output");
    *output = nullptr;
    if (!path)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null input path");
    return withSource(
        source, query, [&](const auto& volume, const auto& options) -> BtsNavigationStatus {
            auto result = std::make_unique<BtsNavigationPath>(*path);
            if (!NavigationPathPostProcessor::process(result->value, volume, options))
                return fail(BTS_NAVIGATION_NOT_READY,
                            "single-Volume post-processing refused this path");
            *output = result.release();
            return BTS_NAVIGATION_SUCCESS;
        });
}
}
