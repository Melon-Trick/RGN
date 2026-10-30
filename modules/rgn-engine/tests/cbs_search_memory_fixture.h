#pragma once

#include <rgn/motion/control/cbs/search_memory.h>

#include <memory>
#include <memory_resource>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include "cbs_output_admission_fixture.h"

namespace cbs_test {
inline void searchMemoryComposition() {
    using namespace rgn;
    using coordination_detail::CbsSearchMemory;
    static_assert(!std::is_copy_constructible_v<CbsSearchMemory>);
    static_assert(!std::is_move_constructible_v<CbsSearchMemory>);
    for (unsigned selection = 0; selection < 4; ++selection) {
        QueryControl control;
        NavigationReservationCbsSettings settings;
        settings.maximumBytes = 4096;
        auto shared = std::make_shared<OutputBudget>(4096);
        if (selection == 1)
            control.memoryBudget = shared;
        else if (selection == 2)
            settings.memoryBudget = shared;
        else if (selection == 3)
            settings.execution.memoryBudget = shared;
        auto external = shared->tryReserve(32);
        std::size_t peak{};
        {
            CbsSearchMemory owner(control, settings, peak);
            if (owner.sharedBudget() != (selection ? shared.get() : nullptr))
                throw std::runtime_error("CBS memory composition selected the wrong ledger");
            std::pmr::vector<std::byte> payload(&owner.resource());
            payload.reserve(64);
            const auto output = coordination_detail::admitCbsOutput(
                1, 3, true, owner.localBudget(), owner.sharedBudget(), peak);
            const auto total = 64 + *coordination_detail::cbsOutputBytes(1, 3, true);
            if (owner.localBudget().used() != total || peak != total
                || shared->used() != 32 + (selection ? total : 0))
                throw std::runtime_error("CBS scratch/output overlap changed ledger accounting");
        }
        if (shared->used() != 32 || shared->reclamations != 0)
            throw std::runtime_error("CBS memory scope leaked or invoked reclamation");
    }
}

inline void searchMemoryRefusal() {
    using namespace rgn;
    for (const bool sharedLimit : {false, true}) {
        QueryControl control;
        NavigationReservationCbsSettings settings;
        settings.maximumBytes = sharedLimit ? 256 : 48;
        auto shared = std::make_shared<OutputBudget>(sharedLimit ? 64 : 256);
        control.memoryBudget = shared;
        auto external = shared->tryReserve(16);
        std::size_t peak = 7;
        coordination_detail::CbsSearchMemory owner(control, settings, peak);
        auto* payload = owner.resource().allocate(48);
        bool refused = false;
        try {
            static_cast<void>(owner.resource().allocate(1));
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        if (!refused || owner.localBudget().used() != 48 || shared->used() != 64 || peak != 48
            || shared->reclamations != 0)
            throw std::runtime_error("CBS local/shared refusal changed charges or peak");
        owner.resource().deallocate(payload, 48);
        if (owner.localBudget().used() != 0 || shared->used() != 16 || peak != 48)
            throw std::runtime_error("CBS refusal rollback erased the retained peak");
    }
}

inline void searchMemoryLifetime() {
    using namespace rgn;
    QueryControl control;
    NavigationReservationCbsSettings settings;
    settings.maximumBytes = 4096;
    control.memoryBudget = std::make_shared<OutputBudget>(4096);
    const std::weak_ptr<RetainedMemoryBudget> weak = control.memoryBudget;
    std::size_t peak{};
    bool cancelled = false;
    try {
        coordination_detail::CbsSearchMemory owner(control, settings, peak);
        control.memoryBudget.reset();
        if (weak.expired())
            throw std::runtime_error("CBS composition did not retain the borrowed shared budget");
        std::pmr::vector<std::byte> scratch(&owner.resource());
        scratch.reserve(64);
        const auto output = coordination_detail::admitCbsOutput(
            1, 3, false, owner.localBudget(), owner.sharedBudget(), peak);
        if (!output.shared || output.local.bytes() != output.shared->bytes()
            || owner.localBudget().used() != 64 + output.local.bytes()
            || owner.sharedBudget()->used() != owner.localBudget().used())
            throw std::runtime_error("final cancellation guard lost a live output lease");
        throw query_detail::QueryFailure(PathStatus::cancelled);
    } catch (const query_detail::QueryFailure& failure) {
        cancelled = failure.status == PathStatus::cancelled;
    }
    if (!cancelled || !weak.expired() || peak <= 64)
        throw std::runtime_error("CBS final cancellation violated resource/lease lifetime");
}
} // namespace cbs_test
