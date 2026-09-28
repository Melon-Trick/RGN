#include <beyond_the_stars/ffi/copy_range.h>
#include <beyond_the_stars/ffi/native_api_coordination_internal.h> // IWYU pragma: keep (opaque handle definition)
#include <beyond_the_stars/ffi/native_api_formation_shared.h>
#include <beyond_the_stars/ffi/native_api_internal.h>
#include <beyond_the_stars/ffi/native_api_schedule_shared.h>
#include <beyond_the_stars/motion/control/navigation_moving_formation.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>

#include <limits>
#include <memory>
#include <optional>
#include <vector>

using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

struct BtsMovingFormation {
    NavigationMovingFormationResult value;
};
namespace {
std::optional<NavigationMovingFormationSettings>
movingSettings(const BtsMovingFormationSettings* source) {
    if (!validStructure(source, sizeof(*source)) || source->reserved || source->reserved2
        || source->maximum_frames > std::numeric_limits<std::size_t>::max()
        || source->maximum_checks > std::numeric_limits<std::size_t>::max())
        return std::nullopt;
    NavigationMovingFormationSettings result;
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
    return protect([&]() -> BtsNavigationStatus {
        std::vector<NavigationMovingFormationAgent> members;
        std::vector<NavigationTransform> guide;
        members.reserve(static_cast<std::size_t>(agentCount));
        guide.reserve(static_cast<std::size_t>(frameCount));
        for (std::size_t i = 0; i < agentCount; ++i) {
            const auto& source = agents[i];
            const auto profile = convertAgentProfile(source.profile);
            if (!profile || !validStructure(source.observed, movementStateSize) || !source.terrain
                || !source.terrain->value)
                return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation member");
            members.push_back({source.id,
                               *profile,
                               convertMovementState(*source.observed),
                               source.terrain->value,
                               source.clearance_radius,
                               source.reservation_radius});
        }
        for (std::size_t i = 0; i < frameCount; ++i)
            guide.push_back({convert(frames[i].translation),
                             convert(frames[i].forward),
                             convert(frames[i].up)});
        auto result = std::make_unique<BtsMovingFormation>();
        result->value =
            table ? reserveMovingFormation(*table->value, revision, members, guide, *config)
                  : buildMovingFormation(members, guide, *config);
        *output = result.release();
        return BTS_NAVIGATION_SUCCESS;
    });
}
void BTS_NATIVE_CALL bts_navigation_moving_formation_destroy(BtsMovingFormation* value) {
    delete value;
}
BtsNavigationStatus BTS_NATIVE_CALL bts_navigation_moving_formation_info(
    const BtsMovingFormation* value, BtsMovingFormationInfo* output) {
    if (!value || !validStructure(output, sizeof(*output)))
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation info");
    const auto& result = value->value;
    *output = {sizeof(*output),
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
                result.admission.seconds}};
    return BTS_NAVIGATION_SUCCESS;
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_copy_frames(const BtsMovingFormation* value,
                                            uint64_t first,
                                            uint64_t count,
                                            BtsMovingFormationFrame* output) {
    if (!value)
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "missing moving formation");
    return copyRange(std::span{value->value.frames}, first, count, output, [](const auto& frame) {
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
    return copyRange(std::span{value->value.tracks}, first, count, output, [](const auto& track) {
        return BtsMovingFormationTrack{track.agent, track.points.size(), track.radius, 0};
    });
}
BtsNavigationStatus BTS_NATIVE_CALL
bts_navigation_moving_formation_copy_points(const BtsMovingFormation* value,
                                            uint64_t track,
                                            uint64_t first,
                                            uint64_t count,
                                            BtsTimedPoint* output) {
    if (!value || track >= value->value.tracks.size())
        return fail(BTS_NAVIGATION_INVALID_ARGUMENT, "invalid moving formation track");
    return copyRange(
        std::span{value->value.tracks[static_cast<std::size_t>(track)].points},
        first,
        count,
        output,
        [](const auto& point) { return BtsTimedPoint{convert(point.position), 0, point.seconds}; });
}
} // extern C
