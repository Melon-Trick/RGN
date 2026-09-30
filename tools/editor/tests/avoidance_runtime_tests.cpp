#include <beyond_the_stars/motion/avoidance/prepared_avoidance_intents.h>
#include <beyond_the_stars/world/volume/volume_builder.h>

#include <array>
#include <cstddef>
#include <exception>
#include <iostream>

#include <bts_editor/avoidance/runtime.h>

#include "assertions.h"
#include "beyond_the_stars/motion/avoidance/avoidance_settings.h"
#include "beyond_the_stars/motion/avoidance/local_avoidance.h"
#include "beyond_the_stars/motion/avoidance/physical_avoidance.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"

namespace {
using namespace bts_editor;
using namespace beyond_the_stars;
using editor_tests::require;

void compareRuntime(bool bounded) {
    AvoidanceSettings settings;
    settings.timeStep = 1.F / 60.F;
    LocalAvoidanceSystem direct(settings);
    auto runtime = createOrcaRuntime(settings);
    auto& solver = runtime->solver();
    require(queryPhysicalAvoidance(solver) && queryPhysicalAvoidanceStep(solver)
                && queryPhysicalAvoidancePreparation(solver),
            "runtime exposes the native optional capability identities");
    const auto volume = VolumeBuilder{}.buildEmpty({{-8, -8, -8}, {8, 8, 8}});
    require(static_cast<bool>(volume), "build real bounded stepping volume");
    std::array<AgentId, 2> ids{};
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const Vec3 position{i == 0 ? -3.F : 3.F, 0, 0};
        const auto original = direct.addAgent(position);
        const auto adapted = solver.addAgent(position);
        require(original && adapted && original == adapted, "stable actor registration");
        ids[i] = *adapted;
    }
    for (int step = 0; step < 480; ++step) {
        for (std::size_t i = 0; i < ids.size(); ++i) {
            const Vec3 preferred{i == 0 ? 2.F : -2.F, 0, 0};
            require(direct.setPreferredVelocity(ids[i], preferred)
                        && solver.setPreferredVelocity(ids[i], preferred),
                    "same opposing actor inputs");
        }
        const bool expected = bounded ? direct.step(*volume.volume) : direct.step();
        require(runtime->step(bounded ? volume.volume.get() : nullptr) == expected,
                "bounded/unbounded adapter preserves native refusal behavior");
        for (const auto id : ids)
            require(direct.position(id) == solver.position(id)
                        && direct.velocity(id) == solver.velocity(id),
                    "every adapted step is exactly equivalent to native stepping");
    }
}
} // namespace
int main() {
    try {
        compareRuntime(false);
        compareRuntime(true);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
