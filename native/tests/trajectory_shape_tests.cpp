#include <beyond_the_stars/navigation/navigation.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;

    const NavigationShape sphere = NavigationShape::sphere(2.0F);
    const NavigationShape capsule = NavigationShape::capsule(1.0F, 2.0F);
    const NavigationShape box = NavigationShape::orientedBox({2.0F, 1.0F, 0.5F});
    ok &= require(sphere.valid() && capsule.valid() && box.valid(),
                  "standard navigation shapes must be valid");
    ok &= require(std::abs(sphere.supportRadius({1.0F, 0.0F, 0.0F}) - 2.0F) < 1.0e-5F
                      && std::abs(capsule.supportRadius({0.0F, 0.0F, 1.0F}) - 3.0F) < 1.0e-5F
                      && std::abs(capsule.supportRadius({1.0F, 0.0F, 0.0F}) - 1.0F) < 1.0e-5F
                      && std::abs(box.supportRadius({1.0F, 0.0F, 0.0F}) - 2.0F) < 1.0e-5F,
                  "shape support radii must respect direction and orientation");

    const auto built =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 4.0F}}, {0.5F, 0.0F, 32'768});
    ok &= require(static_cast<bool>(built), "trajectory fixture volume must build");
    if (!built)
        return EXIT_FAILURE;

    Path path;
    path.points = {{{0.75F, 0.75F, 1.0F}}, {{3.5F, 5.5F, 1.0F}}, {{7.25F, 0.75F, 1.0F}}};
    NavigationTrajectorySettings settings;
    settings.agentRadius = 0.1F;
    settings.maximumChordLength = 0.2F;
    settings.maximumCurveDeviation = 0.01F;
    auto trajectory = NavigationTrajectory::build(path, *built.volume, settings);
    ok &= require(trajectory && trajectory.trajectory->segmentCount() == 2
                      && trajectory.trajectory->sampleCount() > 20
                      && trajectory.trajectory->validFor(*built.volume),
                  "a collision-safe continuous trajectory must build from a path");
    if (!trajectory)
        return EXIT_FAILURE;

    Vec3 previous = path.points.front().position;
    constexpr float samplingStep = 0.05F;
    const auto samplingStepCount =
        static_cast<std::size_t>(std::ceil(trajectory.trajectory->length() / samplingStep));
    for (std::size_t index = 0; index <= samplingStepCount; ++index) {
        const float selected =
            std::min(trajectory.trajectory->length(), static_cast<float>(index) * samplingStep);
        const auto sample = trajectory.trajectory->sample(selected);
        ok &= require(sample
                          && NavigationRaycaster::lineOfSight(
                              *built.volume, previous, sample->position, settings.agentRadius),
                      "every sampled trajectory chord must remain collision free");
        if (sample)
            previous = sample->position;
    }
    const auto midpoint = trajectory.trajectory->sampleNormalized(0.5F);
    ok &= require(midpoint && midpoint->valid() && midpoint->curvature >= 0.0F,
                  "trajectory sampling must expose tangent and curvature");

    const Vec3 retargetedGoal{7.25F, 2.0F, 1.0F};
    ok &= require(trajectory.trajectory->retarget(*built.volume, retargetedGoal)
                      == NavigationTrajectoryBuildStatus::success,
                  "retargeting must update the continuous curve without graph search");
    const auto endpoint = trajectory.trajectory->sampleNormalized(1.0F);
    ok &= require(endpoint && distance(endpoint->position, retargetedGoal) < 1.0e-4F,
                  "retargeting must commit the new endpoint atomically");

    MovementController controller;
    ok &= require(controller.setTrajectory(std::move(*trajectory.trajectory)),
                  "movement controllers must accept continuous trajectories directly");
    ok &= require(
        controller.maintainTrajectory(*built.volume, path.points.front().position, retargetedGoal)
            == NavigationTrajectoryTrackingStatus::retargeted,
        "movement controllers must maintain moving trajectory targets automatically");
    MovementState movement;
    movement.position = path.points.front().position;
    const MovementCommand command = controller.update(movement, 0.05F);
    ok &= require(command.valid && command.desiredForward.lengthSquared() > 0.5F
                      && controller.hasTrajectory(),
                  "trajectory following must produce curvature-aware movement commands");

    ok &= require(built.volume->setOccupied(Int3{1, 1, 1}, true) && controller.trajectory()
                      && !controller.trajectory()->validFor(*built.volume),
                  "volume mutations must invalidate trajectory revision checks");

    NavigationTrajectorySettings exhausted = settings;
    exhausted.maximumSamples = 2;
    const auto overBudget = NavigationTrajectory::build(path, *built.volume, exhausted);
    ok &= require(!overBudget
                      && overBudget.status == NavigationTrajectoryBuildStatus::sampleBudgetExceeded,
                  "trajectory construction must enforce its sample budget");

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
