#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/ffi/abi/structure_sizes.h>
#include <rgn/ffi/engine/event_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/query_conversion.h>
#include <rgn/ffi/engine/query_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/queries/path_conversion.h>
#include <rgn/ffi/queries/path_handle.h>    // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>

namespace {

// ABI <= 1.33 embeds a 184-byte path query. Its trailing scheduling fields must not
// move when a newer library reads an older caller's allocation.
template <std::size_t PathSize>
struct LegacyAsyncQuery {
    std::uint32_t structSize;
    std::uint32_t structVersion;
    alignas(RgnNavigationPathQuery) std::byte path[PathSize];
    std::int32_t priority;
    std::uint64_t maximumQueueWaitMilliseconds;
    std::uint64_t maximumRuntimeMilliseconds;
};
static_assert(sizeof(LegacyAsyncQuery<184>) == 216);
static_assert(offsetof(RgnNavigationPathQuery, maximum_corridor_cells) == 184);

[[nodiscard]] std::optional<std::chrono::milliseconds> milliseconds(uint64_t value) noexcept {
    using Representation = std::chrono::milliseconds::rep;
    if (value > static_cast<uint64_t>(std::numeric_limits<Representation>::max()))
        return std::nullopt;
    return std::chrono::milliseconds{static_cast<Representation>(value)};
}

} // namespace

extern "C" {

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_create(
    const RgnNavigationWorldCreateInfo* createInfo, RgnNavigationWorld** outputWorld) {
    using namespace rgn::ffi_detail;
    if (!outputWorld)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output world is null");
    *outputWorld = nullptr;
    if (!validStructure(createInfo, worldCreateInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid world create structure");
    return protect([&]() -> RgnNavigationStatus {
        *outputWorld = new RgnNavigationWorld();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_world_destroy(RgnNavigationWorld* world) {
    delete world;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_world_add_volume(RgnNavigationWorld* world, const RgnNavigationVolume* volume) {
    using namespace rgn::ffi_detail;
    if (!world || !volume || !volume->value)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid world or volume handle");
    return protect([&]() -> RgnNavigationStatus {
        return world->value->registerVolume(volume->value)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "volume registration failed");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_remove_volume(RgnNavigationWorld* world,
                                                                       uint64_t volumeId) {
    using namespace rgn::ffi_detail;
    if (!world || volumeId == 0)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid world or volume id");
    return protect([&]() -> RgnNavigationStatus {
        return world->value->unregisterVolume(volumeId)
                   ? RGN_NAVIGATION_SUCCESS
                   : fail(RGN_NAVIGATION_INVALID_ARGUMENT, "volume is not registered");
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_world_capture_snapshot(
    const RgnNavigationWorld* world, RgnNavigationSnapshot** outputSnapshot) {
    using namespace rgn::ffi_detail;
    if (!outputSnapshot)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output snapshot is null");
    *outputSnapshot = nullptr;
    if (!world)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid world handle");
    return protect([&]() -> RgnNavigationStatus {
        auto snapshot = std::make_unique<RgnNavigationSnapshot>();
        snapshot->value = world->value->captureSnapshot();
        if (!snapshot->value)
            return fail(RGN_NAVIGATION_INTERNAL_ERROR, "snapshot capture failed");
        *outputSnapshot = snapshot.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_snapshot_destroy(RgnNavigationSnapshot* snapshot) {
    delete snapshot;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_snapshot_get_info(
    const RgnNavigationSnapshot* snapshot, RgnNavigationSnapshotInfo* outputInfo) {
    using namespace rgn::ffi_detail;
    if (!snapshot || !snapshot->value || !validStructure(outputInfo, snapshotInfoSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid snapshot info request");
    outputInfo->generation = snapshot->value->generation();
    outputInfo->volume_count = static_cast<uint64_t>(snapshot->value->volumeCount());
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_snapshot_find_path(const RgnNavigationSnapshot* snapshot,
                                  const RgnNavigationPathQuery* query,
                                  RgnNavigationPath** outputPath) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (outputPath)
        *outputPath = nullptr;
    const auto options = convertQuery(query);
    const float gap = maximumInterVolumeGap(query);
    if (!snapshot || !snapshot->value || !outputPath || !options || gap < 0.0F)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid snapshot path query");
    return protect([&]() -> RgnNavigationStatus {
        return createPath(
            snapshot->value->findPath(convert(query->start), convert(query->goal), *options, gap),
            outputPath);
    });
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_scheduler_create(
    const RgnNavigationSchedulerCreateInfo* createInfo, RgnNavigationScheduler** outputScheduler) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!outputScheduler)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output scheduler is null");
    *outputScheduler = nullptr;
    if (!validStructure(createInfo, schedulerCreateInfoSize) || createInfo->worker_count == 0
        || createInfo->maximum_queued_queries == 0
        || createInfo->maximum_queued_queries > std::numeric_limits<std::size_t>::max())
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid scheduler settings");
    return protect([&]() -> RgnNavigationStatus {
        auto scheduler = std::make_unique<RgnNavigationScheduler>();
        scheduler->value = std::make_shared<NavigationQueryScheduler>(
            NavigationQuerySchedulerSettings{
                static_cast<std::size_t>(createInfo->worker_count),
                static_cast<std::size_t>(createInfo->maximum_queued_queries)},
            hasField(createInfo,
                     offsetof(RgnNavigationSchedulerCreateInfo, events),
                     sizeof(const RgnNavigationEventStream*))
                    && createInfo->events
                ? createInfo->events->value
                : nullptr);
        if (!scheduler->value->valid())
            return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "scheduler creation failed");
        *outputScheduler = scheduler.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_scheduler_destroy(RgnNavigationScheduler* scheduler) {
    delete scheduler;
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_scheduler_get_stats(
    const RgnNavigationScheduler* scheduler, RgnNavigationSchedulerStats* outputStats) {
    using namespace rgn::ffi_detail;
    if (!scheduler || !scheduler->value || !validStructure(outputStats, schedulerStatsSize))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid scheduler stats request");
    const auto stats = scheduler->value->stats();
    outputStats->queued = static_cast<uint64_t>(stats.queued);
    outputStats->running = static_cast<uint64_t>(stats.running);
    outputStats->submitted = stats.submitted;
    outputStats->completed = stats.completed;
    outputStats->cancelled = stats.cancelled;
    outputStats->timed_out = stats.timedOut;
    outputStats->rejected = stats.rejected;
    outputStats->queue_high_watermark = static_cast<uint64_t>(stats.queueHighWatermark);
    outputStats->total_queue_wait_nanoseconds = stats.totalQueueWaitNanoseconds;
    outputStats->total_execution_nanoseconds = stats.totalExecutionNanoseconds;
    return RGN_NAVIGATION_SUCCESS;
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_scheduler_submit(RgnNavigationScheduler* scheduler,
                                const RgnNavigationSnapshot* snapshot,
                                const RgnNavigationAsyncQuery* query,
                                RgnNavigationQuery** outputQuery) {
    using namespace rgn;
    using namespace rgn::ffi_detail;
    if (!outputQuery)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "output query is null");
    *outputQuery = nullptr;
    const bool legacyLayout = query && query->struct_version == RGN_NATIVE_STRUCT_VERSION_1
                              && query->struct_size >= sizeof(LegacyAsyncQuery<184>);
    const bool secondLayout = query && query->struct_version == RGN_NATIVE_STRUCT_VERSION_2
                              && query->struct_size >= sizeof(LegacyAsyncQuery<192>);
    const bool currentLayout = query && query->struct_version == RGN_NATIVE_STRUCT_VERSION_3
                               && query->struct_size >= asyncQuerySize;
    if (!scheduler || !scheduler->value || !snapshot || !snapshot->value
        || (!legacyLayout && !secondLayout && !currentLayout))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid asynchronous query");
    RgnNavigationPathQuery path{};
    std::int32_t priority{};
    std::uint64_t queueWaitMilliseconds{}, runtimeMilliseconds{};
    if (currentLayout) {
        path = query->path;
        // Never interpret priority/budgets following an embedded query as an extension.
        path.struct_size = std::min(path.struct_size, static_cast<std::uint32_t>(sizeof(path)));
        priority = query->priority;
        queueWaitMilliseconds = query->maximum_queue_wait_milliseconds;
        runtimeMilliseconds = query->maximum_runtime_milliseconds;
    } else {
        const auto readLegacy = [&]<std::size_t Size>() {
            LegacyAsyncQuery<Size> legacy{};
            std::memcpy(&legacy, query, sizeof(legacy));
            std::memcpy(&path, legacy.path, sizeof(legacy.path));
            path.struct_size =
                std::min(path.struct_size, static_cast<std::uint32_t>(sizeof(legacy.path)));
            priority = legacy.priority;
            queueWaitMilliseconds = legacy.maximumQueueWaitMilliseconds;
            runtimeMilliseconds = legacy.maximumRuntimeMilliseconds;
        };
        if (secondLayout)
            readLegacy.operator()<192>();
        else
            readLegacy.operator()<184>();
    }
    auto options = convertQuery(&path);
    if (options && currentLayout
        && query->struct_size >= offsetof(RgnNavigationAsyncQuery, observer)
                                     + sizeof(const RgnNavigationQueryObserver*)
        && query->observer)
        options->execution.observer = query->observer->value;
    if (options && currentLayout
        && hasField(
            query, offsetof(RgnNavigationAsyncQuery, costs), sizeof(RgnNavigationTraversalCosts)))
        applyTraversalCosts(*options, query->costs);
    const float gap = maximumInterVolumeGap(&path);
    const auto queueWait = milliseconds(queueWaitMilliseconds);
    const auto runtime = milliseconds(runtimeMilliseconds);
    if (!options || !options->valid() || gap < 0.0F || !queueWait || !runtime)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid asynchronous query settings");
    return protect([&]() -> RgnNavigationStatus {
        AsyncNavigationQuery request;
        request.snapshot = snapshot->value;
        request.start = convert(path.start);
        request.goal = convert(path.goal);
        request.options = *options;
        request.maximumInterVolumeGap = gap;
        request.priority = priority;
        request.maximumQueueWait = *queueWait;
        request.maximumRuntime = *runtime;
        auto handle = scheduler->value->submit(std::move(request));
        if (!handle.valid())
            return fail(RGN_NAVIGATION_BUDGET_EXCEEDED, "scheduler rejected the query");
        auto output = std::make_unique<RgnNavigationQuery>();
        output->value = std::move(handle);
        *outputQuery = output.release();
        return RGN_NAVIGATION_SUCCESS;
    });
}

void RGN_NATIVE_CALL rgn_navigation_query_destroy(RgnNavigationQuery* query) {
    delete query;
}

uint64_t RGN_NATIVE_CALL rgn_navigation_query_id(const RgnNavigationQuery* query) {
    return query ? query->value.id() : 0;
}

RgnNavigationQueryState RGN_NATIVE_CALL
rgn_navigation_query_state(const RgnNavigationQuery* query) {
    return query ? rgn::ffi_detail::convertQueryState(query->value.state())
                 : static_cast<RgnNavigationQueryState>(RGN_NAVIGATION_QUERY_REJECTED);
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_cancel(RgnNavigationQuery* query) {
    using namespace rgn::ffi_detail;
    if (!query)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid query handle");
    return query->value.cancel() ? RGN_NAVIGATION_SUCCESS
                                 : fail(RGN_NAVIGATION_NOT_READY, "query cannot be cancelled");
}

RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_query_wait(RgnNavigationQuery* query,
                                                              uint64_t timeoutMilliseconds) {
    using namespace rgn::ffi_detail;
    const auto timeout = milliseconds(timeoutMilliseconds);
    if (!query || !timeout)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid query wait request");
    return query->value.waitFor(*timeout) ? RGN_NAVIGATION_SUCCESS
                                          : fail(RGN_NAVIGATION_NOT_READY, "query wait timed out");
}

RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_query_get_result(const RgnNavigationQuery* query, RgnNavigationPath** outputPath) {
    using namespace rgn::ffi_detail;
    if (outputPath)
        *outputPath = nullptr;
    if (!query || !outputPath)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid query result request");
    return protect([&]() -> RgnNavigationStatus {
        const auto result = query->value.result();
        if (!result)
            return fail(RGN_NAVIGATION_NOT_READY, "query result is not ready");
        return createPath(*result, outputPath);
    });
}

} // extern "C"
