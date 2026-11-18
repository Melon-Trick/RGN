// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "player_gaze.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace rgn::studio {
namespace {
constexpr auto halfTurn = std::numbers::pi;
constexpr auto fullTurn = 2 * halfTurn;
constexpr auto pole = halfTurn / 2;
bool positive(double value) noexcept {
    return std::isfinite(value) && value > 0;
}
bool demanding(const PreparedMovementPhase& phase, double minimumSpan) noexcept {
    const auto& request = phase.candidate.request();
    return (phase.candidate.program().contact == MovementContact::takeoffAndLanding
            || request.initial.support.has_value() != request.terminal.support.has_value())
           && (request.terminal.position - request.initial.position).length() >= minimumSpan;
}
} // namespace

bool GazeSettings::valid() const noexcept {
    return positive(minimumPassageSpan) && positive(horizon) && receptionLead >= 0
           && receptionLead <= horizon && positive(eyeHeight) && positive(maximumYawRate)
           && positive(maximumPitchRate) && maximumPitch > 0 && maximumPitch < pole
           && maximumPassages != 0;
}
Vec3 gazeDirection(GazeAngles angles) noexcept {
    const auto horizontal = std::cos(angles.pitch);
    return {std::cos(angles.yaw) * horizontal,
            std::sin(angles.pitch),
            std::sin(angles.yaw) * horizontal};
}
GazeAngles advanceGaze(GazeAngles current,
                       GazeAngles freeLook,
                       Vec3 eye,
                       std::optional<GazeCue> cue,
                       const GazeSettings& settings,
                       double elapsed) noexcept {
    if (!settings.valid() || !positive(elapsed) || !std::isfinite(current.yaw)
        || !std::isfinite(current.pitch) || std::abs(current.pitch) >= pole
        || !std::isfinite(freeLook.yaw) || !std::isfinite(freeLook.pitch))
        return current;
    auto target = freeLook;
    if (cue) {
        const auto direction = (cue->point - eye).unit();
        if (direction) {
            const auto horizontal = std::hypot(direction->x, direction->z);
            target.yaw = horizontal > 0 ? std::atan2(direction->z, direction->x) : current.yaw;
            target.pitch = std::atan2(direction->y, horizontal);
        }
    }
    const auto yaw = std::remainder(current.yaw, fullTurn);
    const auto turn = std::remainder(std::remainder(target.yaw, fullTurn) - yaw, fullTurn);
    const auto pitch = std::clamp(target.pitch, -settings.maximumPitch, settings.maximumPitch);
    const auto yawStep = settings.maximumYawRate * elapsed;
    const auto pitchStep = settings.maximumPitchRate * elapsed;
    return {std::remainder(yaw + std::clamp(turn, -yawStep, yawStep), fullTurn),
            current.pitch + std::clamp(pitch - current.pitch, -pitchStep, pitchStep)};
}

void GazeTrack::reset() noexcept {
    source_ = {};
    std::pmr::vector<Passage>(passages_.get_allocator()).swap(passages_);
}
bool GazeTrack::prepare(const MovementSequence& guide, const GazeSettings& settings) noexcept {
    reset();
    if (!settings.valid())
        return false;
    const auto phases = guide.phases();
    // P already bounded prepared phases and G eligible passages: two O(P)
    // scans, O(1) scratch and at most maximumPassages retained records. A
    // single allocation excludes allocator overhead and physical preparation.
    std::size_t count{};
    for (const auto& phase : phases) {
        if (demanding(phase, settings.minimumPassageSpan) && ++count > settings.maximumPassages)
            return false;
    }
    try {
        passages_.reserve(count);
        if (passages_.capacity() > settings.maximumPassages) {
            reset();
            return false;
        }
        for (const auto& phase : phases) {
            if (!demanding(phase, settings.minimumPassageSpan))
                continue;
            const auto& request = phase.candidate.request();
            passages_.push_back(
                {phase.begin,
                 request.terminal.support ? phase.end : phase.begin,
                 request.initial.support ? std::optional(request.initial.position) : std::nullopt,
                 request.terminal.support ? std::optional(request.terminal.position)
                                          : std::nullopt});
        }
    } catch (const std::bad_alloc&) {
        reset();
        return false;
    } catch (const std::length_error&) {
        reset();
        return false;
    }
    source_ = guide.sourceRevision();
    return true;
}

std::optional<GazeCue> GazeTrack::select(SourceRevision source,
                                         double elapsed,
                                         const GazeSettings& settings) const noexcept {
    if (source != source_ || !std::isfinite(elapsed) || elapsed < 0)
        return {};
    // G ordered passages: O(log G) selection, O(1) temporary space and no
    // allocation or query into movement models/world geometry per frame.
    const auto next = std::ranges::upper_bound(passages_, elapsed, {}, &Passage::end);
    if (next == passages_.end())
        return {};
    const auto untilDeparture = next->begin - elapsed;
    if (untilDeparture > settings.horizon)
        return {};
    if (next->departure && (!next->reception || untilDeparture > settings.receptionLead))
        return GazeCue{*next->departure, GazeLandmark::departure, untilDeparture};
    if (next->reception)
        return GazeCue{*next->reception, GazeLandmark::reception, next->end - elapsed};
    return {};
}
} // namespace rgn::studio
