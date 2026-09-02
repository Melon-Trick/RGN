#include <beyond_the_stars/navigation/navigation.h>

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <ratio>

int main() {
    using namespace beyond_the_stars;
    constexpr std::size_t motionSteps = 100'000;
    GroundVehicleMotionModel vehicle;
    SixDofMotionModel flight;
    NavigationMotionState vehicleState;
    NavigationMotionState flightState;
    NavigationMotionControl vehicleControl;
    vehicleControl.throttle = 0.7F;
    vehicleControl.steering = 0.1F;
    NavigationMotionControl flightControl;
    flightControl.throttle = 0.8F;
    flightControl.pitch = 0.05F;
    NavigationMotionEnvironment environment;

    const auto motionBegin = std::chrono::steady_clock::now();
    float checksum{};
    for (std::size_t index = 0; index < motionSteps; ++index) {
        const auto vehicleStep = vehicle.step(vehicleState, vehicleControl, environment, 0.001F);
        const auto flightStep = flight.step(flightState, flightControl, environment, 0.001F);
        if (!vehicleStep.valid() || !flightStep.valid()) {
            std::cerr << "invalid_motion_step=" << index << " vehicle=" << vehicleStep.valid()
                      << " flight=" << flightStep.valid() << '\n';
            return EXIT_FAILURE;
        }
        vehicleState = vehicleStep.state;
        flightState = flightStep.state;
        checksum += vehicleStep.rolloverRisk + flightStep.linearAcceleration.z * 1.0e-6F;
    }
    const auto motionElapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - motionBegin);

    const auto first =
        Volume::empty({{0.0F, 0.0F, 0.0F}, {8.0F, 8.0F, 4.0F}}, {0.5F, 0.0F, 100'000});
    if (!first)
        return EXIT_FAILURE;
    NavigationSpatialQuerySettings spatial;
    spatial.randomSeed = 7;
    constexpr std::size_t queryIterations = 1'000;
    const auto queryBegin = std::chrono::steady_clock::now();
    std::size_t projected{};
    for (std::size_t index = 0; index < queryIterations; ++index)
        projected += NavigationSpatialQuery::randomNavigable(
                         *first.volume, first.volume->volumeBounds(), 16, spatial)
                         .size();
    const auto queryElapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - queryBegin);

    std::cout << "motion_steps=" << motionSteps << '\n'
              << "motion_ms=" << motionElapsed.count() << '\n'
              << "spatial_queries=" << queryIterations << '\n'
              << "spatial_ms=" << queryElapsed.count() << '\n'
              << "projected=" << projected << '\n'
              << "checksum=" << checksum << '\n';
    return projected != 0 && std::isfinite(checksum) ? EXIT_SUCCESS : EXIT_FAILURE;
}
