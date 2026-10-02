
#include <rgn/engine/events/navigation_event_stream.h>
#include <rgn/ffi/engine/event_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/native_api.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
namespace {
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void run() {
    RgnNavigationEventStream* stream{};
    check(rgn_navigation_events_create(2, &stream) == RGN_NAVIGATION_SUCCESS, "stream");
    using namespace rgn;
    stream->value->emit(
        NavigationQueryEvent{7, NavigationQueryEventPhase::finished, PathStatus::staleVolume});
    stream->value->emit(NavigationChunkEvent{8, NavigationChunkEventPhase::loaded, 3});
    std::uint64_t count{};
    check(rgn_navigation_events_drain(stream, nullptr, 1, &count) == RGN_NAVIGATION_INVALID_ARGUMENT
              && count == 0,
          "null output changed stream");
    std::array<RgnNavigationEvent, 2> data{};
    check(rgn_navigation_events_drain(stream, data.data(), 2, &count) == RGN_NAVIGATION_SUCCESS
              && count == 2,
          "drain");
    check(data[0].kind == 1 && data[0].identity == 7 && data[0].detail == 6 && data[0].phase == 2,
          "query payload");
    check(data[1].kind == 2 && data[1].identity == 8 && data[1].detail == 3 && data[1].phase == 2,
          "chunk payload");
    RgnNavigationPlannerRegistry* registry{};
    check(rgn_navigation_planner_registry_create_with_events(stream, &registry)
              == RGN_NAVIGATION_SUCCESS,
          "registry");
    RgnNavigationPlanner* planner{};
    check(rgn_navigation_planner_builtin(RGN_NAVIGATION_SEARCH_A_STAR, &planner)
              == RGN_NAVIGATION_SUCCESS,
          "planner");
    std::uint64_t token{};
    check(rgn_navigation_planner_registry_register(registry, planner, &token)
              == RGN_NAVIGATION_SUCCESS,
          "register");
    check(rgn_navigation_planner_registry_unregister(registry, token) == RGN_NAVIGATION_SUCCESS,
          "unregister");
    check(rgn_navigation_planner_registry_register(registry, planner, &token)
              == RGN_NAVIGATION_SUCCESS,
          "register again");
    RgnNavigationEventStats stats{
        sizeof(RgnNavigationEventStats), RGN_NATIVE_STRUCT_VERSION_1, 0, 0, 0};
    check(rgn_navigation_events_get_stats(stream, &stats) == RGN_NAVIGATION_SUCCESS
              && stats.buffered == 2 && stats.published == 5 && stats.dropped == 1,
          "bounded loss counters");
    check(rgn_navigation_events_drain(stream, data.data(), 2, &count) == RGN_NAVIGATION_SUCCESS
              && data[0].kind == 3 && data[0].phase == 1 && data[1].identity == token
              && data[1].sequence == 5,
          "registry payload/order");
    rgn_navigation_events_destroy(stream);
    check(rgn_navigation_planner_registry_unregister(registry, token) == RGN_NAVIGATION_SUCCESS,
          "producer did not retain stream");
    rgn_navigation_planner_destroy(planner);
    rgn_navigation_planner_registry_destroy(registry);
}
} // namespace
int main() {
    try {
        run();
        std::cout << "Native event ABI contracts passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
