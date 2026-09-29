#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/engine/event_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/query_conversion.h>
#include <beyond_the_stars/ffi/engine/query_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/world_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/queries/policy_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/ffi/world/volume_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>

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
    alignas(BtsNavigationPathQuery) std::byte path[PathSize];
    std::int32_t priority;
    std::uint64_t maximumQueueWaitMilliseconds;
    std::uint64_t maximumRuntimeMilliseconds;
};
static_assert(sizeof(LegacyAsyncQuery<184>) == 216);
static_assert(offsetof(BtsNavigationPathQuery, maximum_corridor_cells) == 184);

[[nodiscard]] std::optional<std::chrono::milliseconds> milliseconds(uint64_t value) noexcept {
    using Representation = std::chrono::milliseconds::rep;
    if (value > static_cast<uint64_t>(std::numeric_limits<Representation>::max()))
        return std::nullopt;
    return std::chrono::milliseconds{static_cast<Representation>(value)};
}

} // namespace

extern "C" {

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_create(
    const BtsNavigationWorldCreateInfo* createInfo, BtsNavigationWorld** outputWorld) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputWorld)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output world is null");
    *outputWorld = nullptr;
    if (!validStructure(createInfo, worldCreateInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid world create structure");
    return protect([&]() -> BtsNavigationStatus {
        *outputWorld = new BtsNavigationWorld();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_world_destroy(BtsNavigationWorld* world) {
    delete world;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_world_add_volume(BtsNavigationWorld* world, const BtsNavigationVolume* volume) {
    using namespace beyond_the_stars::ffi_detail;
    if (!world || !volume || !volume->value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid world or volume handle");
    return protect([&]() -> BtsNavigationStatus {
        return world->value->registerVolume(volume->value)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "volume registration failed");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_remove_volume(BtsNavigationWorld* world,
                                                                       uint64_t volumeId) {
    using namespace beyond_the_stars::ffi_detail;
    if (!world || volumeId == 0)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid world or volume id");
    return protect([&]() -> BtsNavigationStatus {
        return world->value->unregisterVolume(volumeId)
                   ? BTS_NAVIGATION_SUCCESS
                   : fail(BTS_NAVIGATION_INVALID_ARGUMENT, "volume is not registered");
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_world_capture_snapshot(
    const BtsNavigationWorld* world, BtsNavigationSnapshot** outputSnapshot) {
    using namespace beyond_the_stars::ffi_detail;
    if (!outputSnapshot)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output snapshot is null");
    *outputSnapshot = nullptr;
    if (!world)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid world handle");
    return protect([&]() -> BtsNavigationStatus {
        auto snapshot = std::make_unique<BtsNavigationSnapshot>();
        snapshot->value = world->value->captureSnapshot();
        if (!snapshot->value)
            return fail(BTS_NAVIGATION_INTERNAL_ERROR, "snapshot capture failed");
        *outputSnapshot = snapshot.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_snapshot_destroy(BtsNavigationSnapshot* snapshot) {
    delete snapshot;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_snapshot_get_info(
    const BtsNavigationSnapshot* snapshot, BtsNavigationSnapshotInfo* outputInfo) {
    using namespace beyond_the_stars::ffi_detail;
    if (!snapshot || !snapshot->value || !validStructure(outputInfo, snapshotInfoSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid snapshot info request");
    outputInfo->generation = snapshot->value->generation();
    outputInfo->volume_count = static_cast<uint64_t>(snapshot->value->volumeCount());
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_snapshot_find_path(const BtsNavigationSnapshot* snapshot,
                                  const BtsNavigationPathQuery* query,
                                  BtsNavigationPath** outputPath) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (outputPath)
        *outputPath = nullptr;
    const auto options = convertQuery(query);
    const float gap = maximumInterVolumeGap(query);
    if (!snapshot || !snapshot->value || !outputPath || !options || gap < 0.0F)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid snapshot path query");
    return protect([&]() -> BtsNavigationStatus {
        return createPath(
            snapshot->value->findPath(convert(query->start), convert(query->goal), *options, gap),
            outputPath);
    });
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_scheduler_create(
    const BtsNavigationSchedulerCreateInfo* createInfo, BtsNavigationScheduler** outputScheduler) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputScheduler)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output scheduler is null");
    *outputScheduler = nullptr;
    if (!validStructure(createInfo, schedulerCreateInfoSize) || createInfo->worker_count == 0
        || createInfo->maximum_queued_queries == 0
        || createInfo->maximum_queued_queries > std::numeric_limits<std::size_t>::max())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid scheduler settings");
    return protect([&]() -> BtsNavigationStatus {
        auto scheduler = std::make_unique<BtsNavigationScheduler>();
        scheduler->value = std::make_shared<NavigationQueryScheduler>(
            NavigationQuerySchedulerSettings{
                static_cast<std::size_t>(createInfo->worker_count),
                static_cast<std::size_t>(createInfo->maximum_queued_queries)},
            hasField(createInfo,
                     offsetof(BtsNavigationSchedulerCreateInfo, events),
                     sizeof(const BtsNavigationEventStream*))
                    && createInfo->events
                ? createInfo->events->value
                : nullptr);
        if (!scheduler->value->valid())
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "scheduler creation failed");
        *outputScheduler = scheduler.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_scheduler_destroy(BtsNavigationScheduler* scheduler) {
    delete scheduler;
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_scheduler_get_stats(
    const BtsNavigationScheduler* scheduler, BtsNavigationSchedulerStats* outputStats) {
    using namespace beyond_the_stars::ffi_detail;
    if (!scheduler || !scheduler->value || !validStructure(outputStats, schedulerStatsSize))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid scheduler stats request");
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
    return BTS_NAVIGATION_SUCCESS;
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_scheduler_submit(BtsNavigationScheduler* scheduler,
                                const BtsNavigationSnapshot* snapshot,
                                const BtsNavigationAsyncQuery* query,
                                BtsNavigationQuery** outputQuery) {
    using namespace beyond_the_stars;
    using namespace beyond_the_stars::ffi_detail;
    if (!outputQuery)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "output query is null");
    *outputQuery = nullptr;
    const bool legacyLayout = query && query->struct_version == BTS_NATIVE_STRUCT_VERSION_1
                              && query->struct_size >= sizeof(LegacyAsyncQuery<184>);
    const bool secondLayout = query && query->struct_version == BTS_NATIVE_STRUCT_VERSION_2
                              && query->struct_size >= sizeof(LegacyAsyncQuery<192>);
    const bool currentLayout = query && query->struct_version == BTS_NATIVE_STRUCT_VERSION_3
                               && query->struct_size >= asyncQuerySize;
    if (!scheduler || !scheduler->value || !snapshot || !snapshot->value
        || (!legacyLayout && !secondLayout && !currentLayout))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid asynchronous query");
    BtsNavigationPathQuery path{};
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
        && query->struct_size >= offsetof(BtsNavigationAsyncQuery, observer)
                                     + sizeof(const BtsNavigationQueryObserver*)
        && query->observer)
        options->execution.observer = query->observer->value;
    if (options && currentLayout
        && hasField(
            query, offsetof(BtsNavigationAsyncQuery, costs), sizeof(BtsNavigationTraversalCosts)))
        applyTraversalCosts(*options, query->costs);
    const float gap = maximumInterVolumeGap(&path);
    const auto queueWait = milliseconds(queueWaitMilliseconds);
    const auto runtime = milliseconds(runtimeMilliseconds);
    if (!options || !options->valid() || gap < 0.0F || !queueWait || !runtime)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid asynchronous query settings");
    return protect([&]() -> BtsNavigationStatus {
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
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "scheduler rejected the query");
        auto output = std::make_unique<BtsNavigationQuery>();
        output->value = std::move(handle);
        *outputQuery = output.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}

void BTS_NATIVE_CALL bts_navigation_query_destroy(BtsNavigationQuery* query) {
    delete query;
}

uint64_t BTS_NATIVE_CALL bts_navigation_query_id(const BtsNavigationQuery* query) {
    return query ? query->value.id() : 0;
}

BtsNavigationQueryState BTS_NATIVE_CALL
bts_navigation_query_state(const BtsNavigationQuery* query) {
    return query ? beyond_the_stars::ffi_detail::convertQueryState(query->value.state())
                 : static_cast<BtsNavigationQueryState>(BTS_NAVIGATION_QUERY_REJECTED);
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_cancel(BtsNavigationQuery* query) {
    using namespace beyond_the_stars::ffi_detail;
    if (!query)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid query handle");
    return query->value.cancel() ? BTS_NAVIGATION_SUCCESS
                                 : fail(BTS_NAVIGATION_NOT_READY, "query cannot be cancelled");
}

BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_query_wait(BtsNavigationQuery* query,
                                                              uint64_t timeoutMilliseconds) {
    using namespace beyond_the_stars::ffi_detail;
    const auto timeout = milliseconds(timeoutMilliseconds);
    if (!query || !timeout)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid query wait request");
    return query->value.waitFor(*timeout) ? BTS_NAVIGATION_SUCCESS
                                          : fail(BTS_NAVIGATION_NOT_READY, "query wait timed out");
}

BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_query_get_result(const BtsNavigationQuery* query, BtsNavigationPath** outputPath) {
    using namespace beyond_the_stars::ffi_detail;
    if (outputPath)
        *outputPath = nullptr;
    if (!query || !outputPath)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid query result request");
    return protect([&]() -> BtsNavigationStatus {
        const auto result = query->value.result();
        if (!result)
            return fail(BTS_NAVIGATION_NOT_READY, "query result is not ready");
        return createPath(*result, outputPath);
    });
}

} // extern "C"
