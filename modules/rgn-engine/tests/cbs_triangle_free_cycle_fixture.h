#pragma once
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/pair_history_storage.h>
#include <rgn/motion/control/cbs/pairs/pair_metadata_source.h>
#include <rgn/motion/control/cbs/pair_matching/retained_identity_opportunity.h>
#include <rgn/motion/control/cbs/pair_matching/triangle_free_cycle_opportunity.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "cbs_assignment_bound_refinement_fixture.h"
#include "cbs_difference_bounds_fixture.h"
namespace cbs_test::triangle_free_cycle {
using namespace rgn::coordination_detail;
using namespace cbs_test::assignment_bound_refinement;
inline void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class Slots>
void selector() {
    cbs_test::difference_bounds::BoundedMemory memory(150000);
    std::size_t paid = 0;
    {
        Slots slots(&memory);
        const CbsPairMetadataSource source(slots);
        auto hints = CbsWordPairHistoryFactory{}(slots);
        for (auto pair :
             std::array<std::array<std::size_t, 2>, 4>{{{0, 1}, {1, 2}, {2, 3}, {0, 3}}})
            publish(slots, hints, pair[0], pair[1], 3., true, paid);
        const auto words = source();
        std::vector<std::uint32_t> before;
        before.reserve(words.size());
        for (std::size_t i = 0; i < words.size(); ++i)
            before.push_back(words.read(i));
        const NoncopySource opaque(source);
        const CbsTriangleFreeCycleOpportunity cycle;
        require(!CbsRetainedIdentityOpportunity{}(opaque, hints, query, 4),
                "triangle-free cycle contract failed");
        require(cycle(opaque, hints, query, 4) && cycle(opaque, hints, query, 64),
                "triangle-free cycle contract failed");
        require(!cycle(opaque, hints, query, 65), "triangle-free cycle contract failed");
        const auto changed = [](std::size_t a, std::size_t b) noexcept {
            auto q = query(a, b);
            q.firstTick = 1;
            return q;
        };
        require(!cycle(opaque, hints, changed, 4), "triangle-free cycle contract failed");
        for (std::size_t i = 0; i < words.size(); ++i)
            require(before[i] == words.read(i), "triangle-free cycle contract failed");
        require(paid == 8 && memory.peak == 2048 * Slots::entryBytes,
                "triangle-free cycle contract failed");
    }
    require(memory.liveBytes() == 0, "triangle-free cycle contract failed");
}
inline void verify() {
    selector<CbsPairEstimateSlots>();
    selector<CbsPackedActorPairEstimateSlots>();
    std::cout << "triangle_free_cycle_layouts=2 readonly_paid_PMR=passed\n";
}
} // namespace cbs_test::triangle_free_cycle
