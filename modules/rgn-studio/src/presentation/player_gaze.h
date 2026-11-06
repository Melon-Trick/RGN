// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_sequence.h>
#include <memory_resource>
#include <vector>

namespace rgn::studio {
struct GazeSettings {
    double minimumPassageSpan, horizon, receptionLead;
    double eyeHeight, maximumYawRate, maximumPitchRate, maximumPitch;
    std::size_t maximumPassages;
    [[nodiscard]] bool valid() const noexcept;
};
enum class GazeLandmark {
    departure,
    reception
};
struct GazeCue {
    Vec3 point;
    GazeLandmark landmark;
    double timeRemaining;
};
struct GazeAngles {
    double yaw, pitch;
};
[[nodiscard]] Vec3 gazeDirection(GazeAngles) noexcept;
[[nodiscard]] GazeAngles advanceGaze(GazeAngles current,
                                     GazeAngles freeLook,
                                     Vec3 eye,
                                     std::optional<GazeCue>,
                                     const GazeSettings&,
                                     double elapsed) noexcept;

// Prepared-guide presentation data. Owns only a bounded set of endpoints,
// never a trajectory, actuator, reference into a plan or movement authority.
class GazeTrack {
public:
    explicit GazeTrack(std::pmr::memory_resource& memory) : passages_(&memory) {}
    void reset() noexcept;
    [[nodiscard]] bool prepare(const MovementSequence&, const GazeSettings&) noexcept;
    [[nodiscard]] std::optional<GazeCue>
    select(SourceRevision, double elapsed, const GazeSettings&) const noexcept;

private:
    struct Passage {
        double begin, end;
        std::optional<Vec3> departure, reception;
    };
    std::pmr::vector<Passage> passages_;
    SourceRevision source_{};
};
} // namespace rgn::studio
