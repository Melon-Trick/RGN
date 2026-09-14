#include <beyond_the_stars/planning/core/path_composer.h>
#include <iomanip>
#include <iostream>

int main() {
    using namespace beyond_the_stars;
    const Vec3 landing{1, 0, 0};
    const Vec3 next{1.00005F, 0, 0};
    Path first;
    first.points = {{{0, 0, 0}}, {landing}};
    first.discontinuities = {{17, 27, 0, 1}};
    Path second;
    second.points = {{next}, {{2, 0, 0}}};
    second.discontinuities = {{18, 28, 0, 1}};
    auto segments = first;
    static_cast<void>(detail::PathComposer::appendSegment(segments, second));
    auto connectors = first;
    const auto connector = detail::PathComposer::appendConnector(connectors, {next});
    std::cout << std::setprecision(9)
              << "{\"requested_landing\":" << landing.x
              << ",\"requested_connector\":" << next.x
              << ",\"composed_landing\":" << segments.points[segments.discontinuities[0].exitPathPoint].position.x
              << ",\"composed_connector\":" << connectors.points[connector].position.x
              << ",\"segment_points\":" << segments.points.size()
              << ",\"connector_points\":" << connectors.points.size() << "}\n";
}
