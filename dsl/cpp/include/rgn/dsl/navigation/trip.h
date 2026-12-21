// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/dsl/result.h>
#include <rgn/mission/robot.h>

namespace rgn::dsl {
struct Frame {
    MissionTime now;
    const MovementObservation& observation;
    double step;
    WorkContext& logic;
    WorkContext& physical;
    const AvoidancePhaseInput* avoidance{};
};

class LocalHost;
// Exclusive access to the host's journey on its owner thread. Dropping this
// lease releases access only. The host can recover a pending receipt.
class Trip {
public:
    Trip(Trip&& other) noexcept : host_(std::exchange(other.host_, nullptr)) {}
    ~Trip();
    [[nodiscard]] RobotJourneyStep tick(const Frame&) noexcept;
    void cancel() noexcept;
    [[nodiscard]] const RobotJourney& journey() const;

private:
    friend class LocalHost;
    friend class Travel;
    explicit Trip(LocalHost& host) noexcept : host_(&host) {}
    LocalHost* host_;
};

class Travel {
public:
    [[nodiscard]] Result<Trip> start() const noexcept;

private:
    friend class Robot;
    Travel(LocalHost& host, MissionValue destination) noexcept
        : host_(host), destination_(destination) {}
    LocalHost& host_;
    MissionValue destination_;
};
}
