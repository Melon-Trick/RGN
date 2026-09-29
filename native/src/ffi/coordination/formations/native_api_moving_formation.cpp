#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/ffi/abi/structure_sizes.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/ffi/framework/transport/structure_access.h>
#include <beyond_the_stars/ffi/motion/motion_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/ffi/coordination/formations/native_api_formation_shared.h>
#include <beyond_the_stars/ffi/coordination/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/engine_handles.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/engine/native_api_engine_shared.h>
#include <beyond_the_stars/ffi/framework/execution/native_api_execution_control.h>
#include <beyond_the_stars/ffi/framework/transport/copy_range.h>
#include <beyond_the_stars/ffi/motion/motion_conversion.h>
#include <beyond_the_stars/ffi/motion/native_api_schedule_shared.h>
#include <beyond_the_stars/ffi/queries/path_conversion.h>
#include <beyond_the_stars/ffi/world/vector_conversion.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_interruption.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsMovingFormation {
    explicit BtsMovingFormation(std::shared_ptr<RetainedMemoryBudget> ledger)
        : budget(std::move(ledger)), value(budget.get()),
          members(foundation_detail::SharedBudgetAllocator<NavigationMovingFormationAgent>{
              budget.get()}),
          profileLeases(foundation_detail::SharedBudgetAllocator<RetainedMemoryBudget::Reservation>{
              budget.get()}) {}
    std::optional<NavigationServiceMovingFormation> engineProgram;
    const NavigationMovingFormationResult& timeline() const noexcept {
        return engineProgram ? engineProgram->timeline() : value;
    }
    std::shared_ptr<RetainedMemoryBudget> budget;
    NavigationMovingFormationResult value;
    foundation_detail::SharedBudgetVector<NavigationMovingFormationAgent> members;
    foundation_detail::SharedBudgetVector<RetainedMemoryBudget::Reservation> profileLeases;
};
namespace {
template <class Operation>
BtsNavigationStatus protectMovingFormation(Operation&& operation) noexcept {
    return protect([&]() -> BtsNavigationStatus {
        try {
            return operation();
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            return fail(BTS_NAVIGATION_BUDGET_EXCEEDED, "moving formation memory quota exceeded");
        }
    });
}
std::optional<NavigationMovingFormationSettings>
movingSettings(const BtsMovingFormationSettings* source) {
    if (!validStructure(source, 64) || source->reserved || source->reserved2
        || source->maximum_frames > std::numeric_limits<std::size_t>::max()
        || source->maximum_checks > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    NavigationMovingFormationSettings result;
    result.executionMode = NavigationMovingFormationExecution::restAtKnots;
    if (source->struct_size > 64) {
        if (!validStructure(source, 104)
            || (source->struct_size > 104 && source->struct_size != 112
                && !validStructure(source, sizeof(*source)))
            || source->reserved3 || source->reserved4
            || source->maximum_retiming_passes > std::numeric_limits<std::size_t>::max())
            return std::nullopt;
        result.executionMode =
            static_cast<NavigationMovingFormationExecution>(source->execution_mode);
        result.maximumRetimingPasses = static_cast<std::size_t>(source->maximum_retiming_passes);
        result.retimingScale = source->retiming_scale;
        if (source->fitting) {
            const auto config = convertTrajectorySettings(source->fitting);
            if (!config)
                return std::nullopt;
            result.fitting = *config;
        }
        if (source->smoothing) {
            const auto config = convertSmoothingSettings(source->smoothing);
            if (!config)
                return std::nullopt;
            result.smoothing = *config;
        }
    }
    result.mode = static_cast<NavigationMovingFormationMode>(source->mode);
    result.maximumProbeDistance = source->maximum_probe_distance;
    result.probeResolution = source->probe_resolution;
    result.lookAheadDistance = source->look_ahead_distance;
    result.maximumFrames = static_cast<std::size_t>(source->maximum_frames);
    result.maximumChecks = static_cast<std::size_t>(source->maximum_checks);
    if (source->formation) {
        if (!validFormationSettings(source->formation))
            return std::nullopt;
        const auto config = formationSettings(*source->formation);
        if (!config)
            return std::nullopt;
        result.formation = *config;
    }
    if (source->schedule) {
        const auto config = motionScheduleSettings(source->schedule);
        if (!config)
            return std::nullopt;
        result.schedule = *config;
    }
    return result.valid() ? std::optional{result} : std::nullopt;
}
BtsNavigationStatus validateStepOutputs(std::uint64_t count,
                                        BtsMovingFormationStepInfo* info,
                                        BtsMovementState* const* states,
                                        BtsMovementCommand* const* commands) {
    if (!validBuffer(states, count) || !validStructure(info, sizeof(*info)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid group output buffers");
    for (std::size_t i = 0; i < count; ++i)
        if (!validStructure(states[i], sizeof(BtsMovementState))
            || (commands && !validStructure(commands[i], sizeof(BtsMovementCommand))))
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid group output prefix");
    return BTS_NAVIGATION_SUCCESS;
}
void writeStep(const NavigationMovingFormationStep& result,
               BtsMovingFormationStepInfo& info,
               BtsMovementState* const* states,
               BtsMovementCommand* const* commands) {
    info = {sizeof(info),
            BTS_NATIVE_STRUCT_VERSION_1,
            static_cast<uint32_t>(result.status),
            static_cast<uint32_t>(result.failure),
            result.nextPoint,
            result.seconds,
            result.completed ? 1U : 0U,
            0,
            result.next.size()};
    for (std::size_t i = 0; i < result.next.size(); ++i) {
        copyMovementState(result.next[i], *states[i]);
        if (commands)
            copyMovement(result.commands[i], *commands[i]);
    }
}
} // namespace

extern "C" {
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_build(const BtsMovingFormationSettings* settings,
                                      const BtsMovingFormationAgent* agents,
                                      uint64_t agentCount,
                                      const BtsPluginTransform* frames,
                                      uint64_t frameCount,
                                      BtsReservations* table,
                                      uint64_t revision,
                                      BtsMovingFormation** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing moving formation output");
    *output = nullptr;
    const auto config = movingSettings(settings);
    if (!config || !agentCount || !frameCount || !validBuffer(agents, agentCount)
        || !validBuffer(frames, frameCount) || agentCount > config->formation.maximumAgents
        || frameCount > config->maximumFrames || (table && !table->value))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation input");
    return protectMovingFormation([&]() -> BtsNavigationStatus {
        const auto control = executionControl(
            settings->struct_size >= sizeof(*settings) ? settings->execution : nullptr);
        if (!control)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "invalid moving formation execution control");
        auto result = std::make_unique<BtsMovingFormation>(control->memoryBudget);
        const auto interrupted = [&]() {
            const auto status = query_detail::interruptionStatus(*control);
            if (status == PathStatus::success)
                return false;
            result->value.status = status;
            result->value.failure = NavigationMovingFormationFailure::interrupted;
            *output = result.release();
            return true;
        };
        if (interrupted())
            return BTS_NAVIGATION_SUCCESS;
        auto& members = result->members;
        foundation_detail::SharedBudgetVector<NavigationTransform> guide{
            foundation_detail::SharedBudgetAllocator<NavigationTransform>{
                control->memoryBudget.get()}};
        members.reserve(static_cast<std::size_t>(agentCount));
        guide.reserve(static_cast<std::size_t>(frameCount));
        for (std::size_t i = 0; i < agentCount; ++i) {
            if (interrupted())
                return BTS_NAVIGATION_SUCCESS;
            const auto& source = agents[i];
            if (!validStructure(source.profile, agentProfileSize))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation profile");
            if (control->memoryBudget) {
                const auto domains = std::max<uint64_t>(source.profile->domain_count, 1);
                const auto actions = source.profile->action_count;
                constexpr auto extent = 2 * sizeof(NavDomain);
                const auto maximum = std::numeric_limits<std::size_t>::max() / extent;
                if (domains > maximum || actions > maximum - domains)
                    throw foundation_detail::MemoryBudgetExceeded{};
                auto lease = control->memoryBudget->tryReserve(
                    static_cast<std::size_t>(domains + actions) * extent);
                if (!lease)
                    throw foundation_detail::MemoryBudgetExceeded{};
                result->profileLeases.push_back(std::move(*lease));
            }
            auto profile = convertAgentProfile(source.profile);
            if (!profile || !validStructure(source.observed, movementStateSize) || !source.terrain
                || !source.terrain->value)
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation member");
            members.push_back({source.id,
                               std::move(*profile),
                               convertMovementState(*source.observed),
                               source.terrain->value,
                               source.clearance_radius,
                               source.reservation_radius,
                               settings->struct_size >= 112 && settings->reservation_offsets
                                   ? convert(settings->reservation_offsets[i])
                                   : Vec3{}});
        }
        for (std::size_t i = 0; i < frameCount; ++i)
            guide.push_back({convert(frames[i].translation),
                             convert(frames[i].forward),
                             convert(frames[i].up)});
        result->value =
            table
                ? reserveMovingFormation(*table->value, revision, members, guide, *config, *control)
                : buildMovingFormation(members, guide, *config, *control);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_moving_formation_destroy(BtsMovingFormation* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_moving_formation_info(
    const BtsMovingFormation* value, BtsMovingFormationInfo* output) {
    constexpr std::uint32_t legacySize = 104;
    if (!value || !validStructure(output, legacySize)
        || (output->struct_size > legacySize && !validStructure(output, sizeof(*output))))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation info");
    const auto& result = value->timeline();
    const auto outputSize = output->struct_size == legacySize ? legacySize : sizeof(*output);
    const BtsMovingFormationInfo info = {static_cast<std::uint32_t>(outputSize),
                                         BTS_NATIVE_STRUCT_VERSION_1,
                                         static_cast<uint32_t>(result.status),
                                         static_cast<uint32_t>(result.failure),
                                         result.checks,
                                         result.steps,
                                         result.legs,
                                         result.failedAgent,
                                         result.failedFrame,
                                         result.frames.size(),
                                         result.tracks.size(),
                                         {sizeof(BtsReservationConflict),
                                          BTS_NATIVE_STRUCT_VERSION_1,
                                          static_cast<uint32_t>(result.admission.status),
                                          0,
                                          result.admission.otherAgent,
                                          result.admission.seconds},
                                         result.restoration.attempted ? 1U : 0U,
                                         static_cast<std::uint32_t>(result.restoration.status),
                                         static_cast<std::uint32_t>(result.restoration.failure),
                                         0};
    std::memcpy(output, &info, outputSize);
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_copy_frames(const BtsMovingFormation* value,
                                            uint64_t first,
                                            uint64_t count,
                                            BtsMovingFormationFrame* output) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing moving formation");
    return copyRange(
        std::span{value->timeline().frames}, first, count, output, [](const auto& frame) {
            return BtsMovingFormationFrame{{convert(frame.frame.translation),
                                            convert(frame.frame.forward),
                                            convert(frame.frame.up)},
                                           frame.measuredWidth,
                                           frame.selectedWidth,
                                           static_cast<uint32_t>(frame.shape),
                                           frame.narrowed ? 1U : 0U,
                                           0,
                                           frame.columns,
                                           frame.seconds};
        });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_copy_tracks(const BtsMovingFormation* value,
                                            uint64_t first,
                                            uint64_t count,
                                            BtsMovingFormationTrack* output) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing moving formation");
    return copyRange(
        std::span{value->timeline().tracks}, first, count, output, [](const auto& track) {
            return BtsMovingFormationTrack{track.agent, track.points.size(), track.radius, 0};
        });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_copy_points(const BtsMovingFormation* value,
                                            uint64_t track,
                                            uint64_t first,
                                            uint64_t count,
                                            BtsTimedPoint* output) {
    if (!value || track >= value->timeline().tracks.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation track");
    return copyRange(
        std::span{value->timeline().tracks[static_cast<std::size_t>(track)].points},
        first,
        count,
        output,
        [](const auto& point) { return BtsTimedPoint{convert(point.position), 0, point.seconds}; });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_moving_formation_copy_offsets(
    const BtsMovingFormation* value, uint64_t first, uint64_t count, BtsVec3* output) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing moving formation");
    return copyRange(
        std::span{value->timeline().tracks}, first, count, output, [](const auto& track) {
            return convert(track.reservationOffset);
        });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_step(const BtsMovingFormation* value,
                                     uint64_t point,
                                     const BtsMovementState* const* observations,
                                     uint64_t count,
                                     BtsReservations* table,
                                     uint64_t revision,
                                     const BtsExecutionControl* execution,
                                     BtsMovingFormationStepInfo* info,
                                     BtsMovementState* const* next_states,
                                     BtsMovementCommand* const* next_commands) {
    if (!value || value->engineProgram || count != value->members.size()
        || !validBuffer(observations, count)

        || point > std::numeric_limits<std::size_t>::max() || (table && !table->value))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation step buffers");
    const auto outputStatus = validateStepOutputs(count, info, next_states, next_commands);
    if (outputStatus != BTS_NAVIGATION_SUCCESS)
        return outputStatus;
    for (std::size_t index = 0; index < count; ++index)
        if (!validStructure(observations[index], movementStateSize))
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation state prefix");
    return protectMovingFormation([&]() -> BtsNavigationStatus {
        auto control = executionControl(execution);
        if (!control)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT,
                        "invalid moving formation execution control");
        if (!control->memoryBudget && value->budget)
            control->memoryBudget = value->budget;
        const auto interruption = query_detail::interruptionStatus(*control);
        if (interruption != PathStatus::success) {
            NavigationMovingFormationStep stopped;
            stopped.status = interruption;
            stopped.failure = NavigationMovingFormationFailure::interrupted;
            writeStep(stopped, *info, next_states, next_commands);
            return BTS_NAVIGATION_SUCCESS;
        }
        foundation_detail::SharedBudgetVector<NavigationMovingFormationAgent> members{
            foundation_detail::SharedBudgetAllocator<NavigationMovingFormationAgent>{
                control->memoryBudget.get()}};
        std::optional<RetainedMemoryBudget::Reservation> profileScratch;
        if (control->memoryBudget) {
            std::size_t bytes{};
            for (const auto& member : value->members) {
                const auto identityCount =
                    member.profile.domains.values().size() + member.profile.actions.values().size();
                constexpr auto extent = 2 * sizeof(NavDomain);
                if (identityCount > (std::numeric_limits<std::size_t>::max() - bytes) / extent)
                    throw foundation_detail::MemoryBudgetExceeded{};
                bytes += identityCount * extent;
            }
            profileScratch = control->memoryBudget->tryReserve(bytes);
            if (!profileScratch)
                throw foundation_detail::MemoryBudgetExceeded{};
        }
        members.assign(value->members.begin(), value->members.end());
        for (std::size_t index = 0; index < count; ++index)
            members[index].observed = convertMovementState(*observations[index]);
        const auto result = stepMovingFormation(value->timeline(),
                                                members,
                                                static_cast<std::size_t>(point),
                                                table ? table->value.get() : nullptr,
                                                revision,
                                                *control);
        writeStep(result, *info, next_states, next_commands);
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_engine_prepare_moving_formation(
    BtsNavigationEngine* engine,
    BtsReservations* table,
    const BtsReservationRecoveryObservation* observations,
    uint64_t count,
    const BtsPluginTransform* frames,
    uint64_t frameCount,
    const BtsMovingFormationSettings* settings,
    BtsMovingFormation** output) {
    if (!output)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing formation program output");
    *output = nullptr;
    const auto config = movingSettings(settings);
    if (!engine || !engine->value || !table || !table->value || !config || !count
        || !validBuffer(observations, count) || !validBuffer(frames, frameCount) || !frameCount
        || count > config->formation.maximumAgents || frameCount > config->maximumFrames
        || (settings->struct_size >= 112 && settings->reservation_offsets))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine formation input");
    return protectMovingFormation([&]() -> BtsNavigationStatus {
        auto control = executionControl(
            settings->struct_size >= sizeof(*settings) ? settings->execution : nullptr);
        if (!control)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid execution control");
        auto result = std::make_unique<BtsMovingFormation>(control->memoryBudget);
        foundation_detail::SharedBudgetVector<
            NavigationReservationObservation<NavigationEngineAgentHandle>>
            group{foundation_detail::SharedBudgetAllocator<
                NavigationReservationObservation<NavigationEngineAgentHandle>>{
                control->memoryBudget.get()}};
        foundation_detail::SharedBudgetVector<NavigationTransform> guide{
            foundation_detail::SharedBudgetAllocator<NavigationTransform>{
                control->memoryBudget.get()}};
        group.reserve(static_cast<std::size_t>(count));
        guide.reserve(static_cast<std::size_t>(frameCount));
        for (std::size_t i = 0; i < count; ++i) {
            if (!validStructure(&observations[i].observed, sizeof(BtsMovementState)))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine observation");
            group.push_back({agentHandle(observations[i].agent),
                             convertMovementState(observations[i].observed)});
        }
        for (std::size_t i = 0; i < frameCount; ++i)
            guide.push_back({convert(frames[i].translation),
                             convert(frames[i].forward),
                             convert(frames[i].up)});
        result->engineProgram =
            engine->value->prepareMovingFormation(*table->value, group, guide, *config, *control);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_engine_update_moving_formation(BtsNavigationEngine* engine,
                                              BtsMovingFormation* program,
                                              const BtsReservationRecoveryObservation* observations,
                                              uint64_t count,
                                              const BtsExecutionControl* execution,
                                              BtsMovingFormationStepInfo* info,
                                              BtsMovementState* const* next_states,
                                              BtsMovementCommand* const* next_commands) {
    if (!engine || !engine->value || !program || !program->engineProgram
        || !validBuffer(observations, count) || count != program->timeline().tracks.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine formation step");
    const auto outputs = validateStepOutputs(count, info, next_states, next_commands);
    if (outputs != BTS_NAVIGATION_SUCCESS)
        return outputs;
    return protectMovingFormation([&]() -> BtsNavigationStatus {
        auto control = executionControl(execution);
        if (!control)
            return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid execution control");
        if (!control->memoryBudget && program->budget)
            control->memoryBudget = program->budget;
        foundation_detail::SharedBudgetVector<
            NavigationReservationObservation<NavigationEngineAgentHandle>>
            group{foundation_detail::SharedBudgetAllocator<
                NavigationReservationObservation<NavigationEngineAgentHandle>>{
                control->memoryBudget.get()}};
        group.reserve(static_cast<std::size_t>(count));
        for (std::size_t i = 0; i < count; ++i) {
            if (!validStructure(&observations[i].observed, sizeof(BtsMovementState)))
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid Engine observation");
            group.push_back({agentHandle(observations[i].agent),
                             convertMovementState(observations[i].observed)});
        }
        const auto result =
            engine->value->updateMovingFormation(*program->engineProgram, group, *control);
        writeStep(result, *info, next_states, next_commands);
        return BTS_NAVIGATION_SUCCESS;
    });
}

} // extern C
