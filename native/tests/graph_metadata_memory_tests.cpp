#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_graph.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_store.h>

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stop_token>
#include <thread>
#include <utility>

namespace {
using namespace beyond_the_stars;

class Provider final : public INavigationProvider {
public:
    NavDomain domain() const noexcept override {
        return navigation_domains::volume;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{0, 0, 0}, {8, 8, 8}};
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions&) const override {
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }
};

bool require(bool value, const char* message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

bool emptyBudget() {
    auto budget = std::make_shared<RetainedMemoryBudget>(0);
    bool rejected{};
    try {
        // Empty hash tables may own allocator storage (notably MSVC sentinels). A zero ceiling
        // must reject that storage too; either construction or the first mutation can refuse.
        MultiDomainPlanner planner({}, budget);
        planner.disableAutomaticTransitions();
        static_cast<void>(planner.registerProvider(std::make_shared<Provider>()));
    } catch (const std::bad_alloc&) {
        rejected = true;
    }
    return require(rejected && budget->used() == 0,
                   "zero budget must refuse metadata and release every partial allocation");
}

bool retainedSnapshots() {
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    std::shared_ptr<const multi_domain_detail::MultiDomainGraph> reader;
    {
        multi_domain_detail::MultiDomainStore store(budget);
        const auto id = store.registerProvider(std::make_shared<Provider>());
        if (!id)
            return false;
        const auto baseline = budget->used();
        if (!require(baseline > 0, "provider registry and reader indexes must be admitted"))
            return false;
        reader = store.snapshot();
        store.beginTransaction();
        if (!require(budget->used() > baseline, "checkpoint metadata must be admitted"))
            return false;
        store.rollbackTransaction();
        if (!require(budget->used() == baseline, "rollback must release checkpoint metadata"))
            return false;
        store.beginTransaction();
        if (!store.replaceProvider(*id, std::make_shared<Provider>()))
            return false;
        auto occupied = budget->tryReserve(budget->maximum() - budget->used());
        bool rejected{};
        try {
            store.commitTransaction();
        } catch (const std::bad_alloc&) {
            rejected = true;
        }
        if (!require(rejected && store.snapshot() == reader,
                     "publication must refuse new index storage before replacing the reader"))
            return false;
        store.rollbackTransaction();
        occupied.reset();
        if (!require(budget->used() == baseline,
                     "failed publication and rollback must release all staged metadata"))
            return false;
    }
    bool ok = require(budget->used() > 0 && reader->providers().size() == 1,
                      "a surviving reader must keep its admitted indexes after store destruction");
    reader.reset();
    return require(budget->used() == 0, "last reader must release all index storage") && ok;
}

bool admissionSweep() {
    std::size_t refused{};
    std::size_t accepted{};
    for (std::size_t allowance = 0; allowance <= 4096; allowance += 32) {
        auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
        {
            MultiDomainPlanner planner({}, budget);
            planner.disableAutomaticTransitions();
            if (!planner.registerProvider(std::make_shared<Provider>()))
                return false;
            const auto ids = planner.providerIds();
            auto pressure = budget->tryReserve(budget->maximum() - budget->used() - allowance);
            bool rejected{};
            try {
                if (!planner.registerProvider(std::make_shared<Provider>()))
                    return false;
            } catch (const std::bad_alloc&) {
                rejected = true;
            }
            pressure.reset();
            if (rejected) {
                ++refused;
                auto transaction = planner.beginGraphTransaction();
                if (!require(planner.providerIds() == ids,
                             "refused metadata growth must restore the working registry"))
                    return false;
                transaction.commit();
                if (!require(planner.providerIds() == ids,
                             "refused metadata growth must preserve the published graph"))
                    return false;
            } else {
                ++accepted;
            }
        }
        if (!require(budget->used() == 0, "each admission boundary must release all metadata"))
            return false;
    }
    return require(refused > 0 && accepted > 0,
                   "sweep must cover refused and accepted metadata growth");
}

bool concurrentSnapshots() {
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    bool valid = true;
    {
        multi_domain_detail::MultiDomainStore store(budget);
        const auto id = store.registerProvider(std::make_shared<Provider>());
        if (!id)
            return false;
        std::atomic_bool ready{};
        std::jthread reader([&](std::stop_token stop) {
            do {
                const auto snapshot = store.snapshot();
                valid &=
                    snapshot->providers().size() == 1 && static_cast<bool>(snapshot->provider(*id));
                ready.store(true);
                ready.notify_one();
            } while (!stop.stop_requested());
        });
        ready.wait(false);
        for (int update = 0; update < 64; ++update)
            static_cast<void>(store.replaceProvider(*id, std::make_shared<Provider>()));
        reader.request_stop();
        reader.join();
    }
    return require(valid && budget->used() == 0,
                   "concurrent reader destruction must release only its own snapshot's storage");
}
} // namespace

int main() {
    bool ok = emptyBudget();
    ok &= retainedSnapshots();
    ok &= admissionSweep();
    ok &= concurrentSnapshots();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
