#include <beyond_the_stars/native_api.h>

#include <array>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
void require(bool ok, const char* why) {
    if (!ok)
        throw std::runtime_error(why);
}
void contracts() {
    BtsFormationSettings settings = BTS_FORMATION_SETTINGS_INIT;
    settings.maximum_agents = 2;
    settings.maximum_slots = 2;
    settings.maximum_evaluations = 4096;
    settings.shape = BTS_FORMATION_CUSTOM;
    BtsNavigationFormation* job{};
    require(bts_navigation_formation_create(&settings, &job) == BTS_NAVIGATION_SUCCESS, "create");
    BtsFormationInfo info = BTS_FORMATION_INFO_INIT;
    require(bts_navigation_formation_info(job, &info) == BTS_NAVIGATION_NOT_READY, "not completed");
    const BtsPluginTransform frame{{5000, 6000, 7000}, {0, 0, 1}, {0, 1, 0}};
    require(bts_navigation_formation_frame(job, &frame) == BTS_NAVIGATION_SUCCESS,
            "shared frame ABI");
    const std::array<BtsFormationAgent, 2> agents{
        {{1, {-1, 0, 0}, .1F, 1, 0, 2}, {2, {1, 0, 0}, .1F, 1, 0, 1}}};
    for (const auto& agent : agents)
        require(bts_navigation_formation_add(job, &agent) == BTS_NAVIGATION_SUCCESS, "agent");
    require(bts_navigation_formation_add(job, &agents[0]) == BTS_NAVIGATION_INVALID_ARGUMENT,
            "duplicate");
    const std::array<BtsFormationSlot, 2> slots{{{1, {-2, 0, 0}, .2F}, {2, {2, 0, 0}, .2F}}};
    const std::array<double, 4> costs{{10, 1, 1, 10}};
    require(bts_navigation_formation_slots(job, slots.data(), slots.size())
                == BTS_NAVIGATION_SUCCESS,
            "slots");
    require(bts_navigation_formation_costs(job, costs.data(), costs.size())
                == BTS_NAVIGATION_SUCCESS,
            "cost matrix");
    require(bts_navigation_formation_slots(job, nullptr, std::numeric_limits<std::uint64_t>::max())
                == BTS_NAVIGATION_INVALID_ARGUMENT,
            "slot quota before dereference");
    require(bts_navigation_formation_costs(job, nullptr, 4) == BTS_NAVIGATION_INVALID_ARGUMENT,
            "invalid cost buffer");
    require(bts_navigation_formation_execute(job, -1) == BTS_NAVIGATION_INVALID_ARGUMENT,
            "invalid deadline");
    require(bts_navigation_formation_execute(job, 0) == BTS_NAVIGATION_SUCCESS, "execute");
    require(bts_navigation_formation_info(job, &info) == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_SUCCESS && info.total_cost == 2
                && info.assignment_count == 2 && info.shape == BTS_FORMATION_CUSTOM,
            "native optimal assignment");
    BtsFormationAssignment copied{};
    require(bts_navigation_formation_copy_assignments(job, 1, 1, &copied) == BTS_NAVIGATION_SUCCESS
                && copied.agent == 2 && copied.slot == 1 && copied.position.x == -2
                && copied.cost == 1,
            "partial copy preserves identity/layout");
    copied.agent = 911;
    require(bts_navigation_formation_copy_assignments(job, 0, 3, &copied)
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && copied.agent == 911,
            "invalid range writes nothing");
    require(bts_navigation_formation_copy_assignments(job, 2, 0, nullptr) == BTS_NAVIGATION_SUCCESS,
            "empty terminal range");
    require(bts_navigation_formation_execute(job, 0) == BTS_NAVIGATION_INVALID_ARGUMENT,
            "one shot");
    bts_navigation_formation_destroy(job);
    bts_navigation_formation_cancel(nullptr);
    settings.shape = std::numeric_limits<std::uint32_t>::max();
    require(bts_navigation_formation_create(&settings, &job) == BTS_NAVIGATION_INVALID_ARGUMENT
                && !job,
            "unknown shape clears factory output");
}
} // namespace
int main() {
    try {
        contracts();
        std::cout << "Formation ABI contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
