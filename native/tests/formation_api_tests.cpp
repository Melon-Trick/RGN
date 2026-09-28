#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/coordination/navigation_formation.h>

#include <array>
#include <cstddef>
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
void layoutContracts() {
    BtsFormationSettings settings = BTS_FORMATION_SETTINGS_INIT;
    const BtsPluginTransform frame{{3, 5, 7}, {0, 1, 0}, {0, 0, 1}};
    std::array<BtsFormationSlot, 5> slots;
    BtsFormationLayoutInfo info = BTS_FORMATION_LAYOUT_INFO_INIT;
    for (std::uint32_t shape = BTS_FORMATION_LINE; shape < BTS_FORMATION_CUSTOM; ++shape) {
        settings.shape = shape;
        settings.corridor_width = 3;
        require(bts_navigation_formation_layout(
                    &settings, &frame, slots.size(), .4F, &info, slots.data(), slots.size())
                        == BTS_NAVIGATION_SUCCESS
                    && info.status == BTS_PATH_SUCCESS && info.slot_count == slots.size(),
                "generated bounded layout");
        auto config = beyond_the_stars::NavigationFormationSettings{}
                          .layout(static_cast<beyond_the_stars::NavigationFormationShape>(shape))
                          .passageWidth(3);
        const auto expected = beyond_the_stars::generateFormationLayout(
            slots.size(), .4F, {{3, 5, 7}, {0, 1, 0}, {0, 0, 1}}, config);
        require(info.shape == static_cast<std::uint32_t>(expected.shape)
                    && bool(info.narrowed) == expected.narrowed && info.columns == expected.columns,
                "C layout metadata parity");
        for (std::size_t i = 0; i < slots.size(); ++i)
            require(slots[i].id == expected.slots[i].id
                        && slots[i].position.x == expected.slots[i].position.x
                        && slots[i].position.y == expected.slots[i].position.y
                        && slots[i].position.z == expected.slots[i].position.z,
                    "C layout target order and transform parity");
    }
    slots[0].id = 911;
    require(bts_navigation_formation_layout(&settings, &frame, 5, .4F, &info, slots.data(), 4)
                    == BTS_NAVIGATION_INVALID_ARGUMENT
                && slots[0].id == 911,
            "short layout buffer is untouched");
    settings.maximum_evaluations = 2;
    require(bts_navigation_formation_layout(&settings, &frame, 5, .4F, &info, slots.data(), 5)
                    == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_BUDGET_EXCEEDED && info.slot_count == 0
                && slots[0].id == 911,
            "layout budget never leaks partial targets");
    settings = BTS_FORMATION_SETTINGS_INIT;
    settings.shape = BTS_FORMATION_LINE;
    settings.spacing = std::numeric_limits<float>::max() / 2;
    const BtsPluginTransform overflowing{
        {std::numeric_limits<float>::max(), 0, 0}, {0, 1, 0}, {0, 0, 1}};
    require(bts_navigation_formation_layout(&settings, &overflowing, 5, .4F, &info, slots.data(), 5)
                    == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_INVALID_REQUEST && info.slot_count == 0
                && slots[0].id == 911,
            "overflowing frame never publishes nonfinite or partial targets");
}
void contracts() {
    BtsFormationSettings legacy = BTS_FORMATION_SETTINGS_INIT;
    legacy.struct_size = static_cast<uint32_t>(offsetof(BtsFormationSettings, maximum_assignments));
    legacy.maximum_assignments = 0;
    BtsNavigationFormation* oldJob{};
    require(bts_navigation_formation_create(&legacy, &oldJob) == BTS_NAVIGATION_SUCCESS,
            "72-byte settings do not read the new tail");
    bts_navigation_formation_destroy(oldJob);
    ++legacy.struct_size;
    require(bts_navigation_formation_create(&legacy, &oldJob) == BTS_NAVIGATION_INVALID_ARGUMENT,
            "partial optional field is rejected");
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
    require(bts_navigation_formation_next(job) == BTS_NAVIGATION_SUCCESS
                && bts_navigation_formation_info(job, &info) == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_SUCCESS && info.total_cost == 20.5,
            "C ranking preserves reassignment penalties");
    require(bts_navigation_formation_next(job) == BTS_NAVIGATION_SUCCESS
                && bts_navigation_formation_info(job, &info) == BTS_NAVIGATION_SUCCESS
                && info.status == BTS_PATH_NO_PATH && info.assignment_count == 0,
            "C ranking exhaustion");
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
        layoutContracts();
        contracts();
        std::cout << "Formation ABI contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
