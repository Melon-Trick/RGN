#include <rgn/native_api.h>
#include <rgn/planning/coordination/navigation_formation.h>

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
    RgnFormationSettings settings = RGN_FORMATION_SETTINGS_INIT;
    const RgnPluginTransform frame{{3, 5, 7}, {0, 1, 0}, {0, 0, 1}};
    std::array<RgnFormationSlot, 5> slots;
    RgnFormationLayoutInfo info = RGN_FORMATION_LAYOUT_INFO_INIT;
    for (std::uint32_t shape = RGN_FORMATION_LINE; shape < RGN_FORMATION_CUSTOM; ++shape) {
        settings.shape = shape;
        settings.corridor_width = 3;
        require(rgn_navigation_formation_layout(
                    &settings, &frame, slots.size(), .4F, &info, slots.data(), slots.size())
                        == RGN_NAVIGATION_SUCCESS
                    && info.status == RGN_PATH_SUCCESS && info.slot_count == slots.size(),
                "generated bounded layout");
        auto config = rgn::NavigationFormationSettings{}
                          .layout(static_cast<rgn::NavigationFormationShape>(shape))
                          .passageWidth(3);
        const auto expected = rgn::generateFormationLayout(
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
    require(rgn_navigation_formation_layout(&settings, &frame, 5, .4F, &info, slots.data(), 4)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && slots[0].id == 911,
            "short layout buffer is untouched");
    settings.maximum_evaluations = 2;
    require(rgn_navigation_formation_layout(&settings, &frame, 5, .4F, &info, slots.data(), 5)
                    == RGN_NAVIGATION_SUCCESS
                && info.status == RGN_PATH_BUDGET_EXCEEDED && info.slot_count == 0
                && slots[0].id == 911,
            "layout budget never leaks partial targets");
    settings = RGN_FORMATION_SETTINGS_INIT;
    settings.shape = RGN_FORMATION_LINE;
    settings.spacing = std::numeric_limits<float>::max() / 2;
    const RgnPluginTransform overflowing{
        {std::numeric_limits<float>::max(), 0, 0}, {0, 1, 0}, {0, 0, 1}};
    require(rgn_navigation_formation_layout(&settings, &overflowing, 5, .4F, &info, slots.data(), 5)
                    == RGN_NAVIGATION_SUCCESS
                && info.status == RGN_PATH_INVALID_REQUEST && info.slot_count == 0
                && slots[0].id == 911,
            "overflowing frame never publishes nonfinite or partial targets");
}
void contracts() {
    RgnFormationSettings legacy = RGN_FORMATION_SETTINGS_INIT;
    legacy.struct_size = static_cast<uint32_t>(offsetof(RgnFormationSettings, maximum_assignments));
    legacy.maximum_assignments = 0;
    RgnNavigationFormation* oldJob{};
    require(rgn_navigation_formation_create(&legacy, &oldJob) == RGN_NAVIGATION_SUCCESS,
            "72-byte settings do not read the new tail");
    rgn_navigation_formation_destroy(oldJob);
    ++legacy.struct_size;
    require(rgn_navigation_formation_create(&legacy, &oldJob) == RGN_NAVIGATION_INVALID_ARGUMENT,
            "partial optional field is rejected");
    RgnFormationSettings settings = RGN_FORMATION_SETTINGS_INIT;
    settings.maximum_agents = 2;
    settings.maximum_slots = 2;
    settings.maximum_evaluations = 4096;
    settings.shape = RGN_FORMATION_CUSTOM;
    RgnNavigationFormation* job{};
    require(rgn_navigation_formation_create(&settings, &job) == RGN_NAVIGATION_SUCCESS, "create");
    RgnFormationInfo info = RGN_FORMATION_INFO_INIT;
    require(rgn_navigation_formation_info(job, &info) == RGN_NAVIGATION_NOT_READY, "not completed");
    const RgnPluginTransform frame{{5000, 6000, 7000}, {0, 0, 1}, {0, 1, 0}};
    require(rgn_navigation_formation_frame(job, &frame) == RGN_NAVIGATION_SUCCESS,
            "shared frame ABI");
    const std::array<RgnFormationAgent, 2> agents{
        {{1, {-1, 0, 0}, .1F, 1, 0, 2}, {2, {1, 0, 0}, .1F, 1, 0, 1}}};
    for (const auto& agent : agents)
        require(rgn_navigation_formation_add(job, &agent) == RGN_NAVIGATION_SUCCESS, "agent");
    require(rgn_navigation_formation_add(job, &agents[0]) == RGN_NAVIGATION_INVALID_ARGUMENT,
            "duplicate");
    const std::array<RgnFormationSlot, 2> slots{{{1, {-2, 0, 0}, .2F}, {2, {2, 0, 0}, .2F}}};
    const std::array<double, 4> costs{{10, 1, 1, 10}};
    require(rgn_navigation_formation_slots(job, slots.data(), slots.size())
                == RGN_NAVIGATION_SUCCESS,
            "slots");
    require(rgn_navigation_formation_costs(job, costs.data(), costs.size())
                == RGN_NAVIGATION_SUCCESS,
            "cost matrix");
    require(rgn_navigation_formation_slots(job, nullptr, std::numeric_limits<std::uint64_t>::max())
                == RGN_NAVIGATION_INVALID_ARGUMENT,
            "slot quota before dereference");
    require(rgn_navigation_formation_costs(job, nullptr, 4) == RGN_NAVIGATION_INVALID_ARGUMENT,
            "invalid cost buffer");
    require(rgn_navigation_formation_execute(job, -1) == RGN_NAVIGATION_INVALID_ARGUMENT,
            "invalid deadline");
    require(rgn_navigation_formation_execute(job, 0) == RGN_NAVIGATION_SUCCESS, "execute");
    require(rgn_navigation_formation_info(job, &info) == RGN_NAVIGATION_SUCCESS
                && info.status == RGN_PATH_SUCCESS && info.total_cost == 2
                && info.assignment_count == 2 && info.shape == RGN_FORMATION_CUSTOM,
            "native optimal assignment");
    RgnFormationAssignment copied{};
    require(rgn_navigation_formation_copy_assignments(job, 1, 1, &copied) == RGN_NAVIGATION_SUCCESS
                && copied.agent == 2 && copied.slot == 1 && copied.position.x == -2
                && copied.cost == 1,
            "partial copy preserves identity/layout");
    copied.agent = 911;
    require(rgn_navigation_formation_copy_assignments(job, 0, 3, &copied)
                    == RGN_NAVIGATION_INVALID_ARGUMENT
                && copied.agent == 911,
            "invalid range writes nothing");
    require(rgn_navigation_formation_copy_assignments(job, 2, 0, nullptr) == RGN_NAVIGATION_SUCCESS,
            "empty terminal range");
    require(rgn_navigation_formation_execute(job, 0) == RGN_NAVIGATION_INVALID_ARGUMENT,
            "one shot");
    require(rgn_navigation_formation_next(job) == RGN_NAVIGATION_SUCCESS
                && rgn_navigation_formation_info(job, &info) == RGN_NAVIGATION_SUCCESS
                && info.status == RGN_PATH_SUCCESS && info.total_cost == 20.5,
            "C ranking preserves reassignment penalties");
    require(rgn_navigation_formation_next(job) == RGN_NAVIGATION_SUCCESS
                && rgn_navigation_formation_info(job, &info) == RGN_NAVIGATION_SUCCESS
                && info.status == RGN_PATH_NO_PATH && info.assignment_count == 0,
            "C ranking exhaustion");
    rgn_navigation_formation_destroy(job);
    rgn_navigation_formation_cancel(nullptr);
    settings.shape = std::numeric_limits<std::uint32_t>::max();
    require(rgn_navigation_formation_create(&settings, &job) == RGN_NAVIGATION_INVALID_ARGUMENT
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
