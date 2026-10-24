#pragma once
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/partition/strategy.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <ground_builder.h>
#include <ground_builder_rasterization_contract.h>
#include <ground_builder_allocation.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
namespace partition_backend_test {
using namespace rgn;
using namespace rgn::ground::build_detail;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Context final : public rgnGroundBuildContext {
public:
    Context() : rgnGroundBuildContext(true) {}
    std::vector<rgnGroundBuildTimerLabel> started;

protected:
    void doStartTimer(rgnGroundBuildTimerLabel value) override {
        started.push_back(value);
    }
};
struct Fixture {
    Context context;
    std::unique_ptr<rgnGroundBuildHeightfield, void (*)(rgnGroundBuildHeightfield*)> raw;
    std::unique_ptr<rgnGroundBuildCompactHeightfield, void (*)(rgnGroundBuildCompactHeightfield*)>
        compact;
    Fixture()
        : raw(rgnGroundBuildAllocHeightfield(), rgnGroundBuildFreeHeightField),
          compact(rgnGroundBuildAllocCompactHeightfield(), rgnGroundBuildFreeCompactHeightfield) {
        require(bool(raw) && bool(compact), "backend fixture containers");
        constexpr std::array<float, 3> minimum{0, 0, 0}, maximum{8, 4, 8};
        constexpr std::array<float, 12> vertices{0, 0, 0, 8, 0, 0, 8, 0, 8, 0, 0, 8};
        constexpr std::array<int, 6> indices{0, 2, 1, 0, 3, 2};
        constexpr std::array<unsigned char, 2> areas{RGN_GROUND_BUILD_WALKABLE_AREA,
                                                     RGN_GROUND_BUILD_WALKABLE_AREA};
        require(rgnGroundBuildCreateHeightfield(
                    &context, *raw, 8, 8, minimum.data(), maximum.data(), 1, .25F),
                "backend fixture heightfield");
        require(rgnGroundBuildRasterizeTriangles(
                    &context, vertices.data(), indices.data(), areas.data(), 2, *raw, 1)
                    == rgnGroundBuildRasterizationStatus::success,
                "backend fixture rasterization");
        require(rgnGroundBuildBuildCompactHeightfield(&context, 2, 1, *raw, *compact)
                    == rgnGroundBuildCompactStatus::success,
                "backend fixture compact field");
        require(compact->spanCount > 0, "nonempty shared producer fixture");
        context.started.clear();
    }
};
inline void* rejectAllocation(std::size_t, rgnGroundBuildAllocHint) {
    return nullptr;
}
class RejectAllocations final {
public:
    RejectAllocations() {
        rgnGroundBuildAllocSetCustom(rejectAllocation, nullptr);
    }
    ~RejectAllocations() {
        rgnGroundBuildAllocSetCustom(nullptr, nullptr);
    }
    RejectAllocations(const RejectAllocations&) = delete;
    RejectAllocations& operator=(const RejectAllocations&) = delete;
    RejectAllocations(RejectAllocations&&) = delete;
    RejectAllocations& operator=(RejectAllocations&&) = delete;
};
inline void contracts() {
    const std::array modes{GroundRegionPartitioning::watershed,
                           GroundRegionPartitioning::monotone,
                           GroundRegionPartitioning::layers};
    const auto invalid = std::bit_cast<GroundRegionPartitioning>(std::uint32_t{99});
    require(!regionPartition(invalid), "unknown partition has no executable registration");
    for (const auto mode : modes)
        for (bool exhausted : {false, true}) {
            Fixture fixture;
            const auto strategy = regionPartition(mode);
            require(strategy != nullptr, "all declared producer registrations exist");
            const RegionPartitionInput input{fixture.context, *fixture.compact, 1, 4};
            bool accepted{};
            if (exhausted) {
                RejectAllocations rejection;
                accepted = strategy(input);
            } else
                accepted = strategy(input);
            require(accepted != exhausted, "shared producer contract preserves allocation refusal");
            if (accepted)
                require(fixture.compact->maxRegions > 0,
                        "successful partition owns complete regions");
            const auto& events = fixture.context.started;
            const bool distance =
                std::ranges::find(events, RGN_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD)
                != events.end();
            const bool regions =
                std::ranges::find(events, RGN_GROUND_BUILD_TIMER_BUILD_REGIONS) != events.end();
            const bool watershedMode = mode == GroundRegionPartitioning::watershed;
            require(distance == watershedMode, "distance field belongs only to watershed");
            if (watershedMode) {
                require(!events.empty()
                            && events.front() == RGN_GROUND_BUILD_TIMER_BUILD_DISTANCEFIELD,
                        "distance field precedes region work");
                require(regions == !exhausted,
                        "distance allocation refusal short-circuits region construction");
            }
        }
    std::cout << "partition_backend_contracts=6 unknown_registration=1\n";
}
} // namespace partition_backend_test
