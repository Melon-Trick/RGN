#include <chrono>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <vector>

#include <bts_editor/navigation/build.h>

#include "assertions.h"
#include "beyond_the_stars/navigation/foundation/navigation_domain.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "bts_editor/actors/definition.h"

namespace {
using namespace bts_editor;
using namespace beyond_the_stars;
using editor_tests::require;
void buildContracts() {
    const std::vector<Triangle> plane{{{-10, -10, 0}, {10, -10, 0}, {10, 10, 0}},
                                      {{-10, -10, 0}, {10, 10, 0}, {-10, 10, 0}}};
    std::vector<ActorDefinition> actors;
    NavigationBuildInput input{plane, {{-11, -11, -2}, {11, 11, 5}}, actors, {}, {}, 1};
    const INavigationBuilder& builder = nativeNavigationBuilder();
    const auto run = [&] {
        input.actors = actors;
        return builder.build(input, std::chrono::steady_clock::now());
    };
    auto built = run();
    require(built.succeeded && built.state.ground && !built.state.volume
                && built.state.agentGround.empty(),
            "empty editor builds a ground surface without simulation");
    actors.resize(3);
    for (std::size_t i = 0; i < 2; ++i) {
        actors[i].capabilities.customLimits = true;
        actors[i].capabilities.stepHeight = .125F;
    }
    actors[2].navigationDomain = navigation_domains::volume;
    built = run();
    require(built.succeeded && built.state.ground && built.state.volume
                && built.state.agentGround.size() == 3 && built.state.agentGround[0]
                && built.state.agentGround[0] == built.state.agentGround[1]
                && !built.state.agentGround[2],
            "mixed domains build once and equivalent agent policies share their variant");
    const auto retained = built.state.agentGround[0];
    actors[1].capabilities.stepHeight = .25F;
    built = run();
    require(built.succeeded && built.state.agentGround[0] != built.state.agentGround[1]
                && retained->provider,
            "distinct capabilities retain independent variants and previous snapshots survive");
    actors[0].capabilities.slopeDegrees = std::numeric_limits<float>::quiet_NaN();
    built = run();
    require(!built.succeeded && built.state.ground && !built.message.empty(),
            "invalid capabilities reject the candidate and retain diagnostic artifacts");
    actors.erase(actors.begin(), actors.begin() + 2);
    built = run();
    require(built.succeeded && !built.state.ground && built.state.volume
                && built.state.agentGround.empty(),
            "flight-only scene does not construct ground variants");
}
} // namespace
int main() {
    try {
        buildContracts();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
