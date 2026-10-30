#include <rgn/ffi/framework/execution/native_api_execution_control.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/strided_structure_array.h>
#include <rgn/ffi/framework/transport/structure_access.h>
#include <rgn/ffi/motion/host_trajectory_constraint.h>
#include <rgn/ffi/planning/native_incremental.h>
#include <rgn/ffi/world/vector_conversion.h>
#include <rgn/framework/memory/shared_budget_allocator.h>
#include <rgn/motion/control/guidance/execution_contract.h>
#include <rgn/motion/control/navigation_stationary_ground.h>
#include <rgn/native_api.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_interruption.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::ffi_detail;
NavigationStationaryGroundBody body(const RgnStationaryGroundBody& value) {
    return {convert(value.position),
            convert(value.velocity),
            convert(value.acceleration),
            convert(value.center_offset),
            value.radius};
}
using Input = StridedStructureArray<RgnStationaryGroundBody>;
using Bodies = foundation_detail::SharedBudgetVector<NavigationStationaryGroundBody>;
struct CaptureResult {
    RgnNavigationStatus transport{RGN_NAVIGATION_SUCCESS};
    PathStatus status{PathStatus::success};
};
CaptureResult captureBodies(const Input& input,
                            std::size_t count,
                            Bodies& bodies,
                            const QueryControl& execution) {
    if (const auto status = query_detail::interruptionStatus(execution);
        status != PathStatus::success)
        return {RGN_NAVIGATION_SUCCESS, status};
    bodies.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        if (const auto status = query_detail::interruptionStatus(execution);
            status != PathStatus::success)
            return {RGN_NAVIGATION_SUCCESS, status};
        const auto* row = input.at(i);
        if (!row || !validStructure(row, sizeof(*row)))
            return {RGN_NAVIGATION_INVALID_ARGUMENT, PathStatus::invalidRequest};
        bodies.push_back(body(*row));
    }
    return {};
}
void writeWork(const NavigationStationaryGroundWork& work,
               RgnStationaryGroundWork& output) noexcept {
    output.broad_visits = work.broadVisits;
    output.pair_checks = work.pairChecks;
    output.terrain_checks = work.terrainChecks;
}
void writeResult(const NavigationStationaryGroundResult& result,
                 const NavigationStationaryGroundWork& work,
                 RgnStationaryGroundWork& outputWork,
                 RgnStationaryGroundInfo& info) noexcept {
    info.status = static_cast<std::uint32_t>(result.status);
    info.written = result.written;
    info.expanded_nodes = result.expandedNodes;
    writeWork(work, outputWork);
}
} // namespace
extern "C" RgnNavigationStatus RGN_NATIVE_CALL
rgn_navigation_stationary_ground_propose(const RgnStationaryGroundQuery* query,
                                         const RgnStationaryGroundBody* obstacles,
                                         std::uint64_t count,
                                         std::uint64_t stride,
                                         const RgnTrajectoryConstraint* terrain,
                                         const RgnIncrementalSettings* routing,
                                         const RgnExecutionControl* control,
                                         RgnStationaryGroundWork* work,
                                         RgnVec3* output,
                                         std::uint64_t capacity,
                                         RgnStationaryGroundInfo* info) {
    constexpr auto limit = std::numeric_limits<std::size_t>::max();
    constexpr auto prefix = offsetof(RgnStationaryGroundQuery, visibility_policy);
    if (!validStructure(query, prefix) || !validStructure(query->mover, sizeof(*query->mover))
        || !validStructure(work, sizeof(*work)) || !validStructure(info, sizeof(*info))
        || !validConstraint(terrain) || count > limit || stride > limit || capacity > limit
        || query->maximum_bodies > limit || query->maximum_pair_checks > limit
        || work->broad_visits > limit || work->pair_checks > limit || work->terrain_checks > limit
        || (capacity && !output))
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid stationary Ground transport");
    const StridedStructureArray<RgnStationaryGroundBody> input(
        obstacles, static_cast<std::size_t>(count), static_cast<std::size_t>(stride));
    const auto settings = incrementalSettings(routing);
    const auto execution = executionControl(control);
    if (!input.valid() || !settings || !settings->memoryBudget || !execution)
        return fail(RGN_NAVIGATION_INVALID_ARGUMENT, "invalid stationary Ground arrays/settings");
    // Freeze descriptor, settings, work and bodies before the first oracle callback.
    // For B obstacles and K output slots this is O(B+K) capture/initialization,
    // O(B+K) scratch charged to the selected routing ledger. It avoids rereading
    // host transport after callbacks and supports all-or-none output. This adds
    // transport copies to the native borrowed-span port, not a CPU optimization.
    // Oracle, graph/search, allocator and eventual scratch destruction costs are
    // separate; caller arrays/Java storage are excluded from the ledger/RSS claim.
    // Copy only the legacy prefix from old allocations; never read an absent
    // optional tail (including a partially supplied field).
    auto captured = rgn_stationary_ground_query_init();
    std::memcpy(&captured, query, prefix);
    if (hasField(query,
                 offsetof(RgnStationaryGroundQuery, visibility_policy),
                 sizeof(query->visibility_policy)))
        captured.visibility_policy = query->visibility_policy;
    const auto visibility = static_cast<StationaryVisibilityPolicy>(captured.visibility_policy);
    const auto capturedMover = body(*query->mover);
    HostTrajectoryConstraint oracle(*terrain);
    NavigationStationaryGroundWork counts{static_cast<std::size_t>(work->broad_visits),
                                          static_cast<std::size_t>(work->pair_checks),
                                          static_cast<std::size_t>(work->terrain_checks)};
    return protect([&]() -> RgnNavigationStatus {
        NavigationStationaryGroundResult result;
        try {
            if (!guidance_detail::validExecution(*settings, *execution)) {
                writeResult(result, counts, *work, *info);
                return RGN_NAVIGATION_SUCCESS;
            }
            requireStationaryGroundCompute(visibility, *settings);

            if (captured.maximum_bodies <= count) {
                writeResult(result, counts, *work, *info);
                return RGN_NAVIGATION_SUCCESS;
            }
            const auto slots =
                std::min(static_cast<std::size_t>(capacity),
                         navigationStationaryGroundRouteCapacity(static_cast<std::size_t>(count),
                                                                 settings->maximumNodes));
            const auto* ledger = settings->memoryBudget.get();
            foundation_detail::SharedBudgetVector<NavigationStationaryGroundBody> bodies{
                foundation_detail::SharedBudgetAllocator<NavigationStationaryGroundBody>(ledger)};
            const auto capture =
                captureBodies(input, static_cast<std::size_t>(count), bodies, *execution);
            if (capture.transport != RGN_NAVIGATION_SUCCESS)
                return fail(capture.transport, "invalid stationary Ground body");
            if (capture.status != PathStatus::success) {
                writeResult({capture.status}, counts, *work, *info);
                return RGN_NAVIGATION_SUCCESS;
            }
            foundation_detail::SharedBudgetVector<Vec3> points(
                slots, Vec3{}, foundation_detail::SharedBudgetAllocator<Vec3>(ledger));
            const NavigationStationaryGroundQuery request{
                capturedMover,
                convert(captured.target),
                bodies,
                oracle,
                captured.clearance_radius,
                captured.seed_deviation,
                static_cast<std::size_t>(captured.maximum_bodies),
                static_cast<std::size_t>(captured.maximum_pair_checks),
                *settings,
                *execution,
                visibility};
            result = proposeNavigationStationaryGroundRoute(request, points, counts);
            // The native final stamp/control boundary has run. No callbacks follow;
            // nonthrowing O(K) conversion is the only publication operation.
            if (result.status == PathStatus::success)
                for (std::size_t i = 0; i < result.written; ++i)
                    output[i] = convert(points[i]);
        } catch (const std::bad_alloc&) {
            result = {PathStatus::budgetExceeded};
        } catch (const std::length_error&) {
            result = {PathStatus::budgetExceeded};
        } catch (...) {
            // The borrowed C work port preserves consumed quota even when an oracle
            // aborts through the shared exception boundary. O(1) scalar publication;
            // no point prefix or synthetic PathStatus is written for transport errors.
            writeWork(counts, *work);
            throw;
        }
        writeResult(result, counts, *work, *info);
        return RGN_NAVIGATION_SUCCESS;
    });
}

extern "C" RgnNavigationStatus RGN_NATIVE_CALL rgn_navigation_stationary_ground_capacity(
    std::uint64_t bodies, std::uint64_t maximumNodes, std::uint64_t* output) {
    constexpr auto limit = std::numeric_limits<std::size_t>::max();
    if (!output || bodies > limit || maximumNodes > limit)
        return rgn::ffi_detail::fail(RGN_NAVIGATION_INVALID_ARGUMENT,
                                     "invalid stationary Ground capacity extent");
    *output = rgn::navigationStationaryGroundRouteCapacity(static_cast<std::size_t>(bodies),
                                                           static_cast<std::size_t>(maximumNodes));
    return RGN_NAVIGATION_SUCCESS;
}
