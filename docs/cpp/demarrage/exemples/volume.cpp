// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/navigation.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_catalogue.h>
#include <rgn/world/volume.h>
#include <array>
#include <iostream>
#include <memory_resource>
#include <optional>
#include <string>
#include <string_view>

namespace {

// The example world has no obstacles. Its only body is a point.
struct EmptyGeometry final : rgn::VolumeGeometry {
    rgn::SourceRevision revision() const noexcept override {
        return {1, 1};
    }

    rgn::VolumeCheck classify(const rgn::Aabb&, rgn::WorkContext&) override {
        return {rgn::VolumeStatus::ready, rgn::VolumeRegion::free};
    }
};

struct EmptyWorld final : rgn::MovementWorld {
    rgn::SourceRevision revision() const noexcept override {
        return {2, 1};
    }

    rgn::Vec3 gravity() const noexcept override {
        return {};
    }

    rgn::MovementBodyCheck validate(const rgn::MovementCandidate& candidate,
                                    rgn::MovementTrajectory& trajectory,
                                    rgn::WorkContext&) override {
        const auto bounds = trajectory.bounds(0, trajectory.duration());
        const auto status =
            candidate.request().body.value == 1 ? bounds.status : rgn::MovementStatus::unsupported;
        return {
            status, rgn::MovementRefusal::none, rgn::MovementCoverage::wholeMovement, revision()};
    }
};

int failed(std::string_view stage, int code) {
    std::cerr << stage << " failed (" << code << ")\n";
    return 1;
}

} // namespace

int main() {
    auto& memory = *std::pmr::new_delete_resource();
    rgn::WorkBudget setup(10000);
    EmptyGeometry geometry;
    EmptyWorld world;
    const auto bounds = rgn::Aabb::fromCorners({-2, -2, -2}, {2, 2, 2}).value();
    const auto built = rgn::SparseVolumeBuilder().build(
        geometry, {bounds, {}, {1, 1}}, rgn::VolumeSettings(4), {4096, 4096, 64}, setup, memory);
    if (!built.volume)
        return failed("Volume", static_cast<int>(built.status));

    const auto motion =
        rgn::MovementBuilder()
            .kinematics({10, 20, 10, 5}, rgn::MovementMetric::spatial)
            .objective({1, 0, 0})
            .contacts(rgn::MovementContact::endpointSupport, rgn::EndpointSupport::forbidden)
            .velocityTransfer(std::nullopt)
            .controlAcceleration(20);
    const auto description = motion.description();
    if (!description)
        return failed("Movement description", 0);

    const std::array<double, 1> durations{2};
    const std::array<rgn::MovementCatalogueInput, 1> entries{
        {{"example.translation", {3, 1}, *description, {10, durations}}}};
    auto catalogue = rgn::MovementCatalogueBuilder().entries(entries).build(
        {4, 1}, {1, 128, 4, 8192}, setup, memory);
    if (!catalogue.catalogue)
        return failed("Catalogue", static_cast<int>(catalogue.status));

    const rgn::NavigationSettings common{std::string(rgn::searchAlgorithms::dijkstra),
                                         {16, 16, 8192},
                                         {4096, 1e-8, 1e-8},
                                         {16, 8192, 8192},
                                         {1e-8, 1e-8, 1e-8, .25, 4096},
                                         2048,
                                         std::nullopt};
    const std::array<std::string_view, 1> selected{"example.translation"};
    const auto configuration = rgn::NavigationConfigurationBuilder()
                                   .common(common, {5, 1})
                                   .requestPolicy({})
                                   .movements(*catalogue.catalogue, selected, {6, 1})
                                   .movementRequestPolicy({})
                                   .resolve({7, 1}, {128, {1, 128, 4, 8192}}, setup, memory);
    if (!configuration.configuration)
        return failed("Configuration", static_cast<int>(configuration.status));

    rgn::WorkBudget attempt(10000);
    const rgn::SearchRegistry search;
    const std::array<rgn::VolumeMovementVariant, 1> variants{{{{}, 0}}};
    const rgn::MovementState initial{{-.5, 0, 0}, {}, {}, 0};
    const rgn::MovementState goal{{.5, 0, 0}, {}, {}, 0};
    auto result = rgn::NavigationBuilder()
                      .configuration(*configuration.configuration)
                      .body({1}, world)
                      .search(search)
                      .volume(*built.volume, variants, {4096, 4096, 16})
                      .build(initial, goal, {8, 1}, attempt, memory);
    if (!result.plan)
        return failed("Open plan", static_cast<int>(result.problem.issue));

    auto report = result.plan->report();
    while (report.phase == rgn::NavigationPhase::planning)
        report = result.plan->advance(8);

    const auto* path = result.plan->prepared();
    if (report.phase != rgn::NavigationPhase::ready || !path)
        return failed("Plan", static_cast<int>(report.problem.issue));
    std::cout << path->phases().size() << " phase(s), cost=" << path->cost()
              << ", duration=" << path->duration() << '\n';
}
