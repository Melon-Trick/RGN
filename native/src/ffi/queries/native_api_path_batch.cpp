#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/provider_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/ground/ground_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/queries/navigation_path_batch.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsPathBatch {
    NavigationPathBatch value;
};

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_batch_create(const BtsNavigationProvider* provider,
                            const BtsPathBatchSettings* settings,
                            BtsPathBatch** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null batch output");
    *output = nullptr;
    if (!provider || !provider->value || !provider->value->valid()
        || !validStructure(settings, sizeof(*settings))
        || settings->maximum_queries > std::numeric_limits<std::size_t>::max()
        || settings->maximum_result_bytes > std::numeric_limits<std::size_t>::max()
        || settings->worker_count > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid batch settings/provider");
    NavigationPathBatchSettings config{static_cast<std::size_t>(settings->maximum_queries),
                                       static_cast<std::size_t>(settings->maximum_result_bytes),
                                       static_cast<std::size_t>(settings->worker_count)};
    if (!config.valid())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid batch limits");
    return protect([&] {
        *output = new BtsPathBatch{NavigationPathBatch{provider->value, config}};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_add(BtsPathBatch* batch,
                                                             const BtsNavigationPathQuery* query) {
    if (!batch)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null batch");
    return protect([&]() -> BtsNavigationStatus {
        const auto options = convertQuery(query);
        if (!options)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid batch query");
        if (!batch->value.add(convert(query->start), convert(query->goal), *options))
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "batch closed or request quota exceeded");
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_execute(BtsPathBatch* batch) {
    if (!batch)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null batch");
    return protect([&]() -> BtsNavigationStatus {
        return batch->value.execute() ? BTS_NAVIGATION_SUCCESS
                                      : fail(BTS_NAVIGATION_NOT_READY, "batch already executed");
    });
}
void BTS_NATIVE_CALL bts_navigation_batch_cancel(BtsPathBatch* batch) {
    if (batch)
        batch->value.cancel();
}
void BTS_NATIVE_CALL bts_navigation_batch_destroy(BtsPathBatch* batch) {
    delete batch;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_count(const BtsPathBatch* batch,
                                                               uint64_t* output) {
    if (!batch || !output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid batch count");
    *output = batch->value.size();
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_batch_result(const BtsPathBatch* batch,
                                                                uint64_t index,
                                                                uint32_t* status,
                                                                BtsNavigationPath** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null batch result");
    *output = nullptr;
    if (!batch || !status || index >= batch->value.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid batch result index");
    const auto* result = batch->value.result(static_cast<std::size_t>(index));
    if (!result)
        return fail(BTS_NAVIGATION_NOT_READY, "batch not completed");
    return protect([&] {
        *status = static_cast<uint32_t>(result->status);
        if (!result->path.empty())
            *output = new BtsNavigationPath{result->path};
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_ground_capture_provider(
    const BtsGroundNavigation* ground, BtsNavigationProvider** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null provider output");
    *output = nullptr;
    if (!ground)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "null ground source");
#if defined(BEYONDTHESTARS_HAS_GROUND)
    if (!ground->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "empty ground source");
    return protect([&] {
        *output = new BtsNavigationProvider{ground->value};
        return BTS_NAVIGATION_SUCCESS;
    });
#else
    return fail(BTS_NAVIGATION_NOT_SUPPORTED, "ground unavailable in this build");
#endif
}
}
