#pragma once

#include <rgn/motion/control/cbs/output_admission.h>

#include <array>
#include <limits>
#include <stdexcept>
#include <type_traits>

namespace cbs_test {
class OutputBudget final : public rgn::RetainedMemoryBudget {
public:
    explicit OutputBudget(std::size_t maximum) : RetainedMemoryBudget(maximum) {}
    mutable std::size_t reclamations{};

protected:
    bool reclaim(std::size_t) const override {
        ++reclamations;
        return false;
    }
};

inline void outputByteExtent() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    static_assert(!std::is_copy_constructible_v<CbsOutputAdmission>);
    static_assert(std::is_nothrow_move_constructible_v<CbsOutputAdmission>);
    for (const std::size_t agents : {0U, 1U, 24U, 128U}) {
        const auto points = agents * 9;
        const auto base =
            agents * sizeof(NavigationMotionSchedule) + points * sizeof(NavigationTimedPoint);
        if (cbsOutputBytes(agents, points, false) != base
            || cbsOutputBytes(agents, points, true) != base + agents * sizeof(std::size_t))
            throw std::runtime_error("CBS output extent lost fixed/catalog payload accounting");
    }
    const auto maximum = std::numeric_limits<std::size_t>::max();
    if (cbsOutputBytes(0, maximum / sizeof(NavigationTimedPoint) + 1, false)
        || cbsOutputBytes(maximum / sizeof(NavigationMotionSchedule) + 1, 0, false)
        || cbsOutputBytes(1, maximum / sizeof(NavigationTimedPoint), false))
        throw std::runtime_error("CBS output extent admitted overflowing products or sums");
    bool routeOverflowTested = false;
    for (std::size_t agents = 1; agents <= sizeof(NavigationTimedPoint); ++agents) {
        const auto points =
            (maximum - agents * sizeof(NavigationMotionSchedule)) / sizeof(NavigationTimedPoint);
        const auto bytes = cbsOutputBytes(agents, points, false);
        if (bytes && maximum - *bytes < agents * sizeof(std::size_t)) {
            routeOverflowTested = true;
            if (cbsOutputBytes(agents, points, true))
                throw std::runtime_error("CBS catalog identity extent overflow was admitted");
        }
    }
    if (!routeOverflowTested)
        throw std::runtime_error("CBS catalog identity overflow boundary was not exercised");
}

inline void outputAdmissionLifetime() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    const auto bytes = *cbsOutputBytes(2, 6, true);
    OutputBudget local(bytes + 64), shared(bytes + 64);
    auto scratch = local.tryReserve(64);
    auto retained = shared.tryReserve(32);
    std::size_t peak{};
    bool cancelled = false;
    try {
        const auto admission = admitCbsOutput(2, 6, true, local, &shared, peak);
        if (local.used() != bytes + 64 || shared.used() != bytes + 32
            || admission.local.bytes() != bytes || !admission.shared
            || admission.shared->bytes() != bytes || peak != bytes + 64)
            throw std::runtime_error("CBS output leases did not overlap live scratch and payload");
        // The scheduler's final execution check runs with both leases still live.
        throw query_detail::QueryFailure(PathStatus::cancelled);
    } catch (const query_detail::QueryFailure& error) {
        cancelled = error.status == PathStatus::cancelled;
    }
    if (!cancelled || local.used() != 64 || shared.used() != 32 || peak != bytes + 64)
        throw std::runtime_error("CBS output cancellation leaked admission or erased its peak");
    {
        const auto admission = admitCbsOutput(2, 6, false, local, nullptr, peak);
        if (admission.shared || admission.local.bytes() != bytes - 2 * sizeof(std::size_t))
            throw std::runtime_error("CBS fixed-route admission acquired a catalog/shared lease");
    }
    if (local.used() != 64 || local.reclamations != 0 || shared.reclamations != 0)
        throw std::runtime_error("CBS output admission retained leases or invoked reclamation");
}

inline void outputAdmissionRefusal() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    const auto bytes = *cbsOutputBytes(2, 6, true);
    for (const bool localRefuses : {false, true}) {
        OutputBudget local(localRefuses ? bytes - 1 : bytes);
        OutputBudget shared(localRefuses ? bytes : bytes - 1);
        std::size_t peak = 7;
        bool refused = false;
        try {
            static_cast<void>(admitCbsOutput(2, 6, true, local, &shared, peak));
        } catch (const query_detail::QueryFailure& error) {
            refused = error.status == PathStatus::budgetExceeded;
        }
        if (!refused || local.used() != 0 || shared.used() != 0 || peak != 7
            || local.reclamations != 0 || shared.reclamations != 0)
            throw std::runtime_error("CBS output refusal failed atomic rollback without callbacks");
    }
    OutputBudget local(bytes), shared(bytes);
    std::size_t peak{};
    bool refused = false;
    try {
        static_cast<void>(
            admitCbsOutput(1, std::numeric_limits<std::size_t>::max(), true, local, &shared, peak));
    } catch (const query_detail::QueryFailure& error) {
        refused = error.status == PathStatus::budgetExceeded;
    }
    if (!refused || local.used() != 0 || shared.used() != 0 || peak != 0)
        throw std::runtime_error("CBS output overflow acquired a lease before extent validation");
}
} // namespace cbs_test
