#pragma once
#include <rgn/motion/control/cbs/pairs/pair_estimate_slots.h>
#include <rgn/motion/control/cbs/pairs/shared_probe_route_pair_minimum.h>
#include <rgn/motion/control/cbs/search/kernel.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <stdexcept>
namespace cbs_test::pair_minimum {
using namespace rgn;
using namespace rgn::coordination_detail;
struct Memory : std::pmr::memory_resource {
    std::size_t live{}, peak{}, allocations{};
    std::size_t maximum{std::numeric_limits<std::size_t>::max()};
    bool fail{};

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (fail || bytes > maximum - live)
            throw std::bad_alloc{};
        auto* p = std::pmr::new_delete_resource()->allocate(bytes, alignment);
        live += bytes;
        peak = std::max(peak, live);
        ++allocations;
        return p;
    }
    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
        live -= bytes;
        std::pmr::new_delete_resource()->deallocate(p, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
struct Work {
    std::size_t* calls;
    bool cancelled{};
    void operator()() const {
        ++*calls;
        if (cancelled)
            throw query_detail::QueryFailure(PathStatus::cancelled);
    }
};
struct Context {
    std::size_t maximumNodes;
    Work expand;
    double cost(std::size_t a, motion_detail::ReservationDepartureOption o) const {
        return .25 * static_cast<double>(a + o.route + o.tick);
    }
};
struct OriginalSlot {
    std::size_t a, b;
    CbsOption first, second;
    std::optional<double> cost;
    bool valid, exact;
};
inline void coldProbeAndScalarReuse() {
    Memory memory;
    memory.maximum = 64;
    std::size_t calls{}, firstCalls{}, calculated{}, ordinaryCalls{};
    Context context{1, Work{&calls}};
    CbsPairEstimateSlots storage(&memory);
    const CbsRoutePairQuery query{0, 1, 3, 1, 0, 0};
    const auto key = CbsPairQueryIdentity::scalar(0, 1, {0, 0}, {0, 0});
    const auto hash = CbsPairQueryIdentity::slot(key);
    const auto oracle = [&](CbsOption a, CbsOption b, double) -> std::optional<double> {
        ++ordinaryCalls;
        const auto other = CbsPairQueryIdentity::scalar(query.a, query.b, a, b);
        const auto slot = CbsPairQueryIdentity::slot(other);
        static_cast<void>(
            storage.lookup(other, CbsPairEstimateKind::route, slot, 1, context.expand));
        storage.remember(other, CbsPairEstimateKind::route, slot, {5., true});
        return 5.;
    };
    const auto first = [&](CbsOption, CbsOption, double, std::optional<CbsPairEstimate> cached) {
        ++firstCalls;
        if (cached)
            return *cached;
        ++calculated;
        return CbsPairEstimate{3., true};
    };
    const CbsSharedProbeRoutePairMinimum strategy;
    if (strategy(context, query, 100., storage, oracle, first) != 3. || calls != 1
        || firstCalls != 1 || calculated != 1 || ordinaryCalls != 0)
        throw std::runtime_error("cold minimum must consume exactly its first scalar slot read");
    const auto scalar = storage.lookup(key, CbsPairEstimateKind::route, hash, 1, context.expand);
    if (!scalar || scalar->cost != 3. || !scalar->exact || calls != 2)
        throw std::runtime_error("minimum replacement must retain its first scalar certificate");
    if (strategy(context, query, 100., storage, oracle, first) != 3. || calls != 3
        || firstCalls != 1 || calculated != 1)
        throw std::runtime_error("reusable cutoff requires only one charged read");
    if (strategy(context, query, 0., storage, oracle, first) != 3. || calls != 5 || firstCalls != 2
        || calculated != 1 || ordinaryCalls != 1)
        throw std::runtime_error(
            "stricter minimum must reuse scalar and charge the next real read");
    if (memory.peak != CbsPairEstimateSlots::entryBytes || memory.allocations != 1
        || memory.peak > 64)
        throw std::runtime_error("cold minimum must not add retained storage");
}
inline void verify() {
    coldProbeAndScalarReuse();
    std::size_t checked{}, exact{}, cutoff{}, empty{}, calls{};
    const auto mask = [](unsigned value) {
        std::uint64_t result{};
        for (unsigned i = 0; i < 4; ++i)
            if (value & (1U << i))
                result |= std::uint64_t{1} << std::array<unsigned, 4>{0, 1, 31, 63}[i];
        return result;
    };
    for (std::size_t capacity : {1U, 2U, 16U}) {
        Memory memory;
        {
            CbsPairEstimateSlots storage(&memory);
            Context context{capacity, Work{&calls}};
            for (unsigned order = 0; order < 2; ++order)
                for (unsigned first = 1; first < 16; ++first)
                    for (unsigned second = 1; second < 16; ++second)
                        for (std::size_t tick : {0U, 2U}) {
                            const CbsRoutePairQuery q{order,
                                                      order + 1,
                                                      mask(first),
                                                      mask(second),
                                                      std::has_single_bit(mask(first)) ? tick : 0,
                                                      std::has_single_bit(mask(second)) ? tick : 0};
                            const auto actual = [&](CbsOption a,
                                                    CbsOption b) -> std::optional<double> {
                                if ((a.route + b.route + a.tick + b.tick + q.a) % 7 == 0)
                                    return std::nullopt;
                                return context.cost(q.a, a) + context.cost(q.b, b)
                                       + .125 * static_cast<double>((a.route ^ b.route) % 5);
                            };
                            std::optional<double> minimum;
                            for (auto a = q.firstRoutes; a; a &= a - 1)
                                for (auto b = q.secondRoutes; b; b &= b - 1) {
                                    const auto v =
                                        actual({static_cast<std::size_t>(std::countr_zero(a)),
                                                q.firstTick},
                                               {static_cast<std::size_t>(std::countr_zero(b)),
                                                q.secondTick});
                                    if (v && (!minimum || *v < *minimum))
                                        minimum = v;
                                }
                            for (double current : {100., 0., .5, 20., 0.}) {
                                const auto oracle = [&](CbsOption a, CbsOption b, double ceiling) {
                                    // Nested scalar reads deliberately collide with the mask slot.
                                    const CbsPairEstimateKey key{
                                        q.a, q.b, a.route, b.route, a.tick, b.tick};
                                    const auto cached = storage.lookup(key,
                                                                       CbsPairEstimateKind::route,
                                                                       0,
                                                                       capacity,
                                                                       context.expand);
                                    if (cached
                                        && (cached->exact
                                            || (cached->cost && *cached->cost >= ceiling)))
                                        return cached->cost;
                                    const auto value = actual(a, b);
                                    const bool complete = !value || *value < ceiling;
                                    const auto returned =
                                        complete ? value : std::optional<double>{ceiling};
                                    storage.remember(
                                        key, CbsPairEstimateKind::route, 0, {returned, complete});
                                    return returned;
                                };
                                const auto firstOracle =
                                    [&](CbsOption a,
                                        CbsOption b,
                                        double ceiling,
                                        std::optional<CbsPairEstimate> cached) -> CbsPairEstimate {
                                    if (cached
                                        && (cached->exact
                                            || (cached->cost && *cached->cost >= ceiling)))
                                        return *cached;
                                    const auto value = actual(a, b);
                                    const bool complete = !value || *value < ceiling;
                                    const auto returned =
                                        complete ? value : std::optional<double>{ceiling};
                                    const auto key = CbsPairQueryIdentity::scalar(q.a, q.b, a, b);
                                    storage.remember(key,
                                                     CbsPairEstimateKind::route,
                                                     CbsPairQueryIdentity::slot(key),
                                                     {returned, complete});
                                    return {returned, complete};
                                };
                                const auto value = CbsSharedProbeRoutePairMinimum{}(
                                    context, q, current, storage, oracle, firstOracle);
                                ++checked;
                                if (value.has_value() != minimum.has_value())
                                    throw std::runtime_error("mask minimum lost noPath");
                                if (!value) {
                                    ++empty;
                                    continue;
                                }
                                if (*value > current) {
                                    ++exact;
                                    if (*value != *minimum)
                                        throw std::runtime_error(
                                            "positive impact changed uncapped minimum");
                                } else {
                                    ++cutoff;
                                    if (*minimum > current)
                                        throw std::runtime_error(
                                            "cutoff caused an inadmissible positive impact");
                                }
                            }
                        }
            if (memory.peak != capacity * CbsPairEstimateSlots::entryBytes
                || CbsPairEstimateSlots::entryBytes > 64 || memory.allocations != 1)
                throw std::runtime_error("shared slot pool grew");
        }
        if (memory.live)
            throw std::runtime_error("shared pool leaked");
    }
    {
        Memory memory;
        CbsPairEstimateSlots storage(&memory);
        Context context{0, Work{&calls, true}};
        bool refused{};
        try {
            static_cast<void>(storage.lookup({}, CbsPairEstimateKind::mask, 0, 0, context.expand));
        } catch (const query_detail::QueryFailure& e) {
            refused = e.status == PathStatus::cancelled;
        }
        if (!refused || memory.allocations)
            throw std::runtime_error("control refusal precedence changed");
        context.expand.cancelled = false;
        refused = false;
        try {
            static_cast<void>(storage.lookup({}, CbsPairEstimateKind::mask, 0, 0, context.expand));
        } catch (const query_detail::QueryFailure& e) {
            refused = e.status == PathStatus::budgetExceeded;
        }
        if (!refused || memory.allocations)
            throw std::runtime_error("zero capacity was allocated");
        memory.fail = true;
        refused = false;
        try {
            static_cast<void>(storage.lookup({}, CbsPairEstimateKind::mask, 0, 1, context.expand));
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        if (!refused || memory.live)
            throw std::runtime_error("failed pool allocation retained storage");
    }
    std::cout << "queries=" << checked << " exact_impacts=" << exact
              << " cutoff_certificates=" << cutoff << " no_path=" << empty
              << " old_slot_bytes=" << sizeof(OriginalSlot)
              << " current_slot_bytes=" << CbsPairEstimateSlots::entryBytes
              << "; shared mask certificate/storage contract passed\n";
}

} // namespace cbs_test::pair_minimum
