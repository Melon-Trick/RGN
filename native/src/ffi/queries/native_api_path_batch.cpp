#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>         // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/provider_handle.h>     // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/ground/ground_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/native_api.h>
#include <rgn/planning/queries/navigation_path_batch.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>

using namespace rgn;
using namespace rgn::ffi_detail;

struct RgnPathBatch {
    NavigationPathBatch value;
};

extern "C" {
RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_batch_create(const RgnNavigationProvider* provider,
                            const RgnPathBatchSettings* settings,
                            RgnPathBatch** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null batch output");
    *output = nullptr;
    if (!provider || !provider->value || !provider->value->valid()
        || !validStructure(settings, sizeof(*settings))
        || settings->maximum_queries > std::numeric_limits<std::size_t>::max()
        || settings->maximum_result_bytes > std::numeric_limits<std::size_t>::max()
        || settings->worker_count > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid batch settings/provider");
    NavigationPathBatchSettings config{static_cast<std::size_t>(settings->maximum_queries),
                                       static_cast<std::size_t>(settings->maximum_result_bytes),
                                       static_cast<std::size_t>(settings->worker_count)};
    if (!config.valid())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid batch limits");
    return protect([&] {
        *output = new RgnPathBatch{NavigationPathBatch{provider->value, config}};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_add(RgnPathBatch* batch,
                                                             const RgnNavigationPathQuery* query) {
    if (!batch)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null batch");
    return protect([&]() -> RgnNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid batch query");
        if (!batch->value.add(convert(query->start), convert(query->goal), *options))
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "batch closed or request quota exceeded");
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_execute(RgnPathBatch* batch) {
    if (!batch)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null batch");
    return protect([&]() -> RgnNavigationStatus {
        return batch->value.execute() ? RGN_NAVIGATION_SUCCESS
                                      : fail(RGN_NAVIGATION_NOT_READY, "batch already executed");
    });
}
void RGN_NATIVE_CALL rgn_navigation_batch_cancel(RgnPathBatch* batch) {
    if (batch)
        batch->value.cancel();
}
void RGN_NATIVE_CALL rgn_navigation_batch_destroy(RgnPathBatch* batch) {
    delete batch;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_count(const RgnPathBatch* batch,
                                                               uint64_t* output) {
    if (!batch || !output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid batch count");
    *output = batch->value.size();
    return RGN_NAVIGATION_SUCCESS;
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_batch_result(const RgnPathBatch* batch,
                                                                uint64_t index,
                                                                uint32_t* status,
                                                                RgnNavigationPath** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null batch result");
    *output = nullptr;
    if (!batch || !status || index >= batch->value.size())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid batch result index");
    const auto* result = batch->value.result(static_cast<std::size_t>(index));
    if (!result)
        return fail(RGN_NAVIGATION_NOT_READY, "batch not completed");
    return protect([&] {
        *status = static_cast<uint32_t>(result->status);
        if (!result->path.empty())
            *output = new RgnNavigationPath{result->path};
        return RGN_NAVIGATION_SUCCESS;
    });
}
RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_ground_capture_provider(
    const RgnGroundNavigation* ground, RgnNavigationProvider** output) {
    if (!output)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!ground)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "null ground source");
#if defined(RGN_HAS_GROUND)
    if (!ground->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "empty ground source");
    return protect([&] {
        *output = new RgnNavigationProvider{ground->value};
        return RGN_NAVIGATION_SUCCESS;
    });
#else
    return fail(RGN_NAVIGATION_NOT_SUPPORTED, "ground unavailable in this build");
#endif
}
}
