#include <beyond_the_stars/navigation/providers/navigation_kinematic_link_builder.h>
#include <beyond_the_stars/navigation/volume/volume.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>
#include <beyond_the_stars/planning/core/navigation_domain_transition.h>

#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
using namespace beyond_the_stars;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}
} // namespace

int main() {
    const auto first = Volume::empty({{0, 0, 0}, {4, 4, 4}}, {0.5F, 0, 32'768});
    const auto second = Volume::empty({{4.5F, 0, 0}, {8.5F, 4, 4}}, {0.5F, 0, 32'768});
    if (!first.volume || !second.volume)
        return EXIT_FAILURE;
    const std::array sources{NavigationKinematicLinkSource{1, first.volume->immutableSnapshot()},
                             NavigationKinematicLinkSource{2, second.volume->immutableSnapshot()},
                             NavigationKinematicLinkSource{3, nullptr}};
    NavigationKinematicLinkSettings settings;
    settings.maximumGap = 1;
    const auto batch = NavigationKinematicLinkBuilder::generateBallistic(sources, settings);
    bool ok = require(batch.links.size() == 1 && batch.diagnostics.consideredPairs == 3
                          && batch.diagnostics.rejectedGeometry == 2,
                      "builder must return candidate data and classify invalid volume pairs");
    if (batch.links.empty())
        return EXIT_FAILURE;
    const auto& link = batch.links.front();
    ok &= require(link.id == 0 && link.fromProvider == 1 && link.toProvider == 2 && link.valid()
                      && link.constraint.motion == NavigationTransitionMotion::ballistic
                      && link.constraint.duration > 0,
                  "candidate must retain physical data without assigning a graph identity");
    const auto repeated = NavigationKinematicLinkBuilder::generateBallistic(sources, settings);
    ok &= require(repeated.links.size() == 1 && repeated.links.front().entry == link.entry
                      && repeated.links.front().exit == link.exit
                      && repeated.links.front().constraint.duration == link.constraint.duration
                      && repeated.links.front().constraint.entryDirection
                             == link.constraint.entryDirection,
                  "candidate generation must be deterministic for the same snapshots");
    settings.maximumProviderPairs = 1;
    const auto capped = NavigationKinematicLinkBuilder::generateBallistic(sources, settings);
    ok &= require(capped.diagnostics.budgetExhausted && capped.diagnostics.consideredPairs == 1
                      && capped.links.size() == 1,
                  "pair budget must count exactly the work performed");
    settings.maximumProviderPairs = 10;
    settings.maximumLaunchSpeed = 0;
    const auto impossible = NavigationKinematicLinkBuilder::generateBallistic(sources, settings);
    ok &= require(impossible.links.empty() && impossible.diagnostics.rejectedKinematics == 1,
                  "impossible speed envelope must reject the ballistic candidate");
    const auto guided =
        NavigationKinematicLinkBuilder::buildGuided(1, 2, {{1, 2, 2}, {3, 2, 3}, {5, 2, 2}}, 5);
    ok &= require(guided && guided->id == 0 && guided->valid()
                      && guided->constraint.guidePoints.size() == 3,
                  "guided data must be independently constructible without a graph");
    ok &= require(!NavigationKinematicLinkBuilder::buildGuided(0, 2, {{0, 0, 0}, {1, 0, 0}}, 5)
                      && !NavigationKinematicLinkBuilder::buildGuided(1, 2, {{0, 0, 0}}, 5)
                      && !NavigationKinematicLinkBuilder::buildGuided(
                          1, 2, {{0, 0, 0}, {1, 0, 0}}, std::numeric_limits<float>::quiet_NaN()),
                  "invalid guided data must fail before graph publication");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
