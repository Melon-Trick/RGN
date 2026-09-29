#include <beyond_the_stars/motion/avoidance/reciprocal/physical_modes.h>
#include <beyond_the_stars/motion/avoidance/reciprocal/vector3.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <utility>

using namespace beyond_the_stars::avoidance_detail;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
double norm(const Vector3& value) {
    return std::hypot(double(value.x()), double(value.y()), double(value.z()));
}
bool close(const Vector3& a, const Vector3& b) {
    return norm(a - b) <= 1.e-6;
}
bool finite(const Vector3& value) {
    return std::isfinite(value.x()) && std::isfinite(value.y()) && std::isfinite(value.z());
}
ReciprocalIntent headOn() {
    // Different nominal limits and body sizes; preferences deliberately exceed those limits.
    return {{8, 0, 0}, {12, 0, 0}, {-2, 0, 0}, {0, 0, 1}, 3, 1, .2F + .8F, 10, .02F};
}
void stationaryAndDistinctProfiles() {
    auto intent = headOn();
    const auto first = orcaIntentCorrection(intent);
    require(close(first, {0, -.25F, 0}), "distinct nominal caps determine the approach bias");
    intent.relativePosition = -intent.relativePosition;
    std::swap(intent.preferred, intent.otherPreferred);
    std::swap(intent.maximumSpeed, intent.otherMaximumSpeed);
    require(close(orcaIntentCorrection(intent), -first),
            "reciprocal headings choose opposite sides");
    intent = headOn();
    intent.preferred = {};
    require(close(orcaIntentCorrection(intent), {0, -.0625F, 0}),
            "a stationary preference can receive a bias from an approaching neighbour");
    intent.otherPreferred = {};
    require(orcaIntentCorrection(intent) == Vector3{}, "two absent headings create no motion bias");
    intent = headOn();
    intent.maximumSpeed = 1;
    require(close(orcaIntentCorrection(intent), {0, -.125F, 0}),
            "the lower profile cap changes nominal approach time");
    intent.combinedRadius = 2;
    require(close(orcaIntentCorrection(intent), {0, -.25F, 0}),
            "body separation changes the geometric preference");
}
void geometryAndBoundaries() {
    auto intent = headOn();
    intent.relativePosition = {8, 2, 0};
    require(orcaIntentCorrection(intent) == Vector3{}, "a clear nominal miss needs no bias");
    intent.relativePosition = {8, .5F, 0};
    const auto partial = orcaIntentCorrection(intent);
    require(std::abs(norm(partial) - .125) < 1.e-6
                && std::abs(partial * intent.relativePosition) < 1.e-6F && partial.z() == 0,
            "only missing lateral separation is shared inside the motion plane");
    intent = headOn();
    intent.timeHorizon = 2;
    require(orcaIntentCorrection(intent) == Vector3{},
            "horizon endpoint is outside the bias window");
    intent.timeHorizon = 10;
    intent.timeStep = 2;
    require(orcaIntentCorrection(intent) == Vector3{},
            "immediate contact belongs to the safety solver");
    intent = headOn();
    intent.preferred = -intent.preferred;
    intent.otherPreferred = -intent.otherPreferred;
    require(orcaIntentCorrection(intent) == Vector3{}, "diverging headings need no passing bias");
    intent = headOn();
    intent.relativePosition = {};
    require(orcaIntentCorrection(intent) == Vector3{}, "coincident centres supply no lateral axis");
    intent = headOn();
    intent.planeNormal = {1, 0, 0};
    require(orcaIntentCorrection(intent) == Vector3{},
            "parallel plane normal leaves certification in charge");
    intent = headOn();
    intent.relativePosition = {0, 8, 0};
    intent.preferred = {0, 12, 0};
    intent.otherPreferred = {0, -2, 0};
    intent.planeNormal = {1, 0, 0};
    require(close(orcaIntentCorrection(intent), {0, 0, -.25F}),
            "three-dimensional plane is respected");
    intent = headOn();
    intent.planeNormal = {};
    require(close(orcaIntentCorrection(intent), {0, 0, .25F}),
            "free 3D uses a deterministic nonparallel axis");
}
void preferenceMagnitude() {
    const auto expected = orcaIntentCorrection(headOn());
    for (float magnitude :
         {1.F, 1000.F, 1.e20F, 1.e-22F, 1.e-30F, std::numeric_limits<float>::denorm_min()}) {
        auto intent = headOn();
        intent.preferred = {magnitude, 0, 0};
        intent.otherPreferred = {-magnitude, 0, 0};
        require(close(orcaIntentCorrection(intent), expected),
                "finite preference magnitude must not erase its nominal heading");
    }
    auto intent = headOn();
    intent.relativePosition = {std::numeric_limits<float>::max(), 0, 0};
    require(finite(orcaIntentCorrection(intent)),
            "unrepresentable geometry yields a finite optional bias");
}
} // namespace
int main() {
    try {
        stationaryAndDistinctProfiles();
        geometryAndBoundaries();
        preferenceMagnitude();
        std::cout
            << "ORCA geometric intent contracts passed; physical certification remains separate\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
