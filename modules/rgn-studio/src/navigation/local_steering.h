// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "journey.h"
#include "simulation/force_steering_world.h"

namespace rgn::studio {
struct LocalSteeringSettings {
    JourneySettings journey;
    simulation::LinearNeighborSettings neighbor;
    SteeringSettings steering;
    Vec3 retargetOffset;
    double duration, maximumBrakeDuration, markerRadius;
};
PreviewDefinition localSteeringPreview(SceneDomain);
LocalSteeringSettings localSteeringSettings(SceneDomain, LocalSteeringScene);

// Studio owns the schedule and display data. The movement owner proposes commands,
// and ForceHost applies or reconciles them using its existing physics.
class LocalSteeringControl final : public JourneyControl {
public:
    LocalSteeringControl(const PreviewScene&,
                         LocalSteeringScene,
                         LocalSteeringSettings,
                         std::pmr::memory_resource&);
    void frame(double elapsed);
    bool finished() const noexcept;
    bool request(JourneyAction) noexcept override {
        return false;
    }
    bool requestEdit(const PreviewDefinition&, const JourneySettings&) override {
        return false;
    }
    EditReport editReport() const noexcept override {
        return {EditPhase::none, EditIssue::none, world_.revision()};
    }
    const JourneySettings& settings() const noexcept override {
        return settings_;
    }
    const NavigationConfiguration& configuration() const noexcept override {
        return configuration_;
    }
    JourneyReport report() const noexcept override;
    JourneyView view() const noexcept override;

private:
    void advance();
    void prepare();
    void continueAtBoundary();
    void submit(const MovementCommand&);
    void settleStop();
    void fail(std::string_view, ExecutionProblem = {});
    void observePeer();
    bool running() const noexcept;

    const LocalSteeringScene scenario_;
    const JourneySettings settings_;
    const double duration_, markerRadius_;
    const Vec3 retargetOffset_;
    const std::optional<AvoidanceVelocityPlane> plane_;
    std::pmr::memory_resource& memory_;
    simulation::SceneWorld world_;
    simulation::LinearNeighbor neighbor_;
    simulation::ForceHost host_;
    simulation::ForceSteeringWorld steeringWorld_;
    NavigationConfiguration configuration_;
    NavigationBuilder builder_;
    SteeringRegistry registry_;
    SteeringComposition intent_{};
    std::shared_ptr<const MovementModel> model_;
    WorkBudget navigation_, physics_;
    WorkContext physical_;
    std::optional<MovementExecution> execution_;
    std::optional<MovementObservation> peer_, boundary_;
    std::optional<ExecutionReceipt> receipt_;
    std::string_view problem_;
    ExecutionProblem executionProblem_;
    JourneyPhase phase_{JourneyPhase::idle};
    double backlog_{};
    bool targetChanged_{}, proofRevoked_{};
};
} // namespace rgn::studio
