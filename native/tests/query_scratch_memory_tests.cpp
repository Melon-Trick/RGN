#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/multi_domain/multi_domain_planner.h>
#include <beyond_the_stars/planning/multi_domain/navigation_transition_generator.h>

#include <array>
#include <atomic>
#include <barrier>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using namespace beyond_the_stars;
using foundation_detail::BudgetMemoryResource;
using foundation_detail::MemoryBudgetExceeded;

static_assert(
    std::is_convertible_v<BudgetMemoryResource*, foundation_detail::BudgetAllocator<int>>);
static_assert(std::is_convertible_v<foundation_detail::BudgetAllocator<int>,
                                    foundation_detail::BudgetAllocator<std::byte>>);
static_assert(std::is_convertible_v<foundation_detail::SharedBudgetAllocator<int>,
                                    foundation_detail::SharedBudgetAllocator<std::byte>>);

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

class Provider final : public INavigationProvider {
public:
    NavDomain domain() const noexcept override {
        return navigation_domains::ground;
    }
    bool valid() const noexcept override {
        return true;
    }
    Aabb bounds() const noexcept override {
        return {{0, 0, 0}, {10, 10, 10}};
    }
    PathResult findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const override {
        ++calls;
        receivedBudget = options.execution.memoryBudget == observedBudget;
        if (observedBudget)
            observedBytes = observedBudget->used();
        if (fail)
            throw std::runtime_error("provider fixture failure");
        Path path;
        path.points = {{start}, {goal}};
        path.length = distance(start, goal);
        path.cost = path.length;
        return {PathStatus::success, std::move(path), {}};
    }
    mutable std::atomic_size_t calls;
    mutable std::atomic_size_t observedBytes;
    mutable std::atomic_bool receivedBudget;
    std::shared_ptr<RetainedMemoryBudget> observedBudget;
    bool fail{};
};

bool admissionBeforeProviderQuery() {
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    NavigationService service({}, budget);
    auto provider = std::make_shared<Provider>();
    const auto region = service.registerProvider(provider);
    const auto agent = service.registerAgent({});
    if (!region || !agent)
        return false;
    auto work = engine_detail::ServicePlanning::begin(service, *agent, {1, 1, 1}, {9, 1, 1}, {});
    auto occupied = budget->tryReserve(budget->maximum() - budget->used());
    if (!occupied || !work)
        return false;
    // Exhaust scratch after request admission; token admission is tested separately.
    engine_detail::ServicePlanning::prepare(service, *work);
    if (!engine_detail::ServicePlanning::publish(service, std::move(*work)))
        return false;
    work.reset();
    const auto status = service.status(*agent);
    bool ok =
        require(status.pathStatus == PathStatus::budgetExceeded && provider->calls == 0,
                "exhausted global admission must refuse query scratch before invoking providers");
    occupied.reset();
    if (!service.navigate(*agent, {1, 1, 1}, {9, 1, 1}))
        return false;
    ok &= require(service.status(*agent).state == NavigationServiceState::followingPath
                      && provider->calls != 0,
                  "releasing pressure must allow a retry without rebuilding the provider");
    return ok;
}

template <template <typename> class Vector>
bool growthAndAlignment() {
    RetainedMemoryBudget budget(256);
    BudgetMemoryResource resource(budget);
    bool ok = true;
    {
        Vector<std::uint64_t> values(&resource);
        values.resize(16, 42);
        const auto charged = values.capacity() * sizeof(std::uint64_t);
        ok &= require(budget.used() == charged, "vector capacity must be charged before use");
        bool denied = false;
        try {
            values.reserve(32);
        } catch (const MemoryBudgetExceeded&) {
            denied = true;
        }
        ok &= require(
            denied && values.size() == 16 && values.front() == 42 && budget.used() == charged,
            "growth must include old/new overlap and leave the old vector intact on refusal");
        denied = false;
        try {
            static_cast<void>(resource.allocate(std::numeric_limits<std::size_t>::max()));
        } catch (const MemoryBudgetExceeded&) {
            denied = true;
        }
        ok &= require(denied && budget.used() == charged, "overflow must not alter admission");
    }
    struct alignas(64) Aligned {
        std::array<std::byte, 64> bytes{};
    };
    {
        Vector<Aligned> aligned(&resource);
        aligned.resize(2);
        ok &= require(reinterpret_cast<std::uintptr_t>(aligned.data()) % alignof(Aligned) == 0
                          && budget.used() == aligned.capacity() * sizeof(Aligned),
                      "over-alignment must be forwarded without untracked allocation metadata");
    }
    return ok && require(budget.used() == 0, "destroyed containers must release their charge");
}

class FailingResource final : public std::pmr::memory_resource {
    void* do_allocate(std::size_t, std::size_t) override {
        throw std::bad_alloc{};
    }
    void do_deallocate(void*, std::size_t, std::size_t) override {}
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};

bool objectAdmission() {
    struct alignas(64) Object {
        std::array<std::byte, 64> bytes{};
        explicit Object(bool& attempted, bool fail) {
            attempted = true;
            if (fail)
                throw std::runtime_error("fixture construction failure");
        }
    };
    RetainedMemoryBudget budget(sizeof(Object));
    BudgetMemoryResource resource(budget);
    bool attempted = false;
    bool failed = false;
    try {
        static_cast<void>(foundation_detail::makeBudgetUnique<Object>(&resource, attempted, true));
    } catch (const std::runtime_error&) {
        failed = true;
    }
    bool ok = require(attempted && failed && budget.used() == 0,
                      "failed object construction must release its admitted allocation");
    auto first = foundation_detail::makeBudgetUnique<Object>(&resource, attempted, false);
    ok &= require(budget.used() == sizeof(Object)
                      && reinterpret_cast<std::uintptr_t>(first.get()) % alignof(Object) == 0,
                  "object allocation must preserve alignment and charge its storage");
    attempted = false;
    failed = false;
    try {
        static_cast<void>(foundation_detail::makeBudgetUnique<Object>(&resource, attempted, false));
    } catch (const MemoryBudgetExceeded&) {
        failed = true;
    }
    ok &= require(failed && !attempted && budget.used() == sizeof(Object),
                  "object admission must fail before invoking its constructor");
    auto moved = std::move(first);
    ok &= require(!first && moved && budget.used() == sizeof(Object),
                  "moving ownership must preserve the allocation and its charge");
    moved.reset();
    auto unbudgeted = foundation_detail::makeBudgetUnique<Object>(nullptr, attempted, false);
    ok &= require(unbudgeted && budget.used() == 0,
                  "null resource must keep standalone object ownership unbudgeted");
    FailingResource upstream;
    BudgetMemoryResource failing(budget, BudgetMemoryResource::Reclamation::forbidden, &upstream);
    attempted = false;
    failed = false;
    try {
        static_cast<void>(foundation_detail::makeBudgetUnique<Object>(&failing, attempted, false));
    } catch (const MemoryBudgetExceeded&) {
        return false;
    } catch (const std::bad_alloc&) {
        failed = true;
    }
    return require(ok && failed && !attempted && budget.used() == 0,
                   "upstream object failure must release admission before construction");
}

bool sharedObjectAdmission() {
    struct alignas(64) Object {
        std::array<std::byte, 64> bytes{};
        explicit Object(bool& attempted, bool fail) {
            attempted = true;
            if (fail)
                throw std::runtime_error("fixture shared construction failure");
        }
    };
    using foundation_detail::SharedBudgetAllocator;
    RetainedMemoryBudget budget(4096);
    SharedBudgetAllocator<Object> allocator(&budget);
    bool attempted = false;
    bool failed = false;
    try {
        static_cast<void>(std::allocate_shared<Object>(allocator, attempted, true));
    } catch (const std::runtime_error&) {
        failed = true;
    }
    bool ok = require(attempted && failed && budget.used() == 0,
                      "shared constructor failure must release object and control-block admission");
    auto object = std::allocate_shared<Object>(allocator, attempted, false);
    const auto charged = budget.used();
    ok &= require(charged > sizeof(Object)
                      && reinterpret_cast<std::uintptr_t>(object.get()) % alignof(Object) == 0,
                  "allocate_shared must admit its control block and preserve object alignment");
    auto pressure = budget.tryReserve(budget.maximum() - budget.used());
    attempted = false;
    failed = false;
    try {
        static_cast<void>(std::allocate_shared<Object>(allocator, attempted, false));
    } catch (const MemoryBudgetExceeded&) {
        failed = true;
    }
    ok &= require(
        pressure && failed && !attempted,
        "shared admission must reject before construction under concurrent ledger pressure");
    pressure.reset();
    std::weak_ptr<Object> weak = object;
    std::jthread release([value = std::move(object)]() mutable { value.reset(); });
    release.join();
    ok &=
        require(weak.expired() && budget.used() == charged,
                "weak references must retain the allocation charge after cross-thread destruction");
    weak.reset();
    ok &= require(budget.used() == 0,
                  "last weak reference must release the complete shared allocation");
    SharedBudgetAllocator<int> survivor;
    {
        RetainedMemoryBudget temporary(1024);
        survivor = SharedBudgetAllocator<int>(&temporary);
    }
    auto afterOwner = std::allocate_shared<int>(survivor, 42);
    auto unbudgeted = std::allocate_shared<int>(SharedBudgetAllocator<int>{}, 7);
    return require(
        ok && *afterOwner == 42 && *unbudgeted == 7,
        "allocator copies must survive the ledger facade and support standalone ownership");
}

bool concurrentSharedObjects() {
    using foundation_detail::SharedBudgetAllocator;
    using Payload = std::array<std::byte, 64>;
    RetainedMemoryBudget calibration(4096);
    auto probe = std::allocate_shared<Payload>(SharedBudgetAllocator<Payload>(&calibration));
    const auto bytes = calibration.used();
    RetainedMemoryBudget budget(4 * bytes);
    SharedBudgetAllocator<Payload> allocator(&budget);
    std::atomic_size_t admitted{};
    std::atomic_size_t refused{};
    std::barrier gate(8);
    {
        std::array<std::jthread, 8> workers;
        for (auto& worker : workers)
            worker = std::jthread([&] {
                std::shared_ptr<Payload> value;
                try {
                    value = std::allocate_shared<Payload>(allocator);
                    ++admitted;
                } catch (const MemoryBudgetExceeded&) {
                    ++refused;
                }
                gate.arrive_and_wait();
            });
    }
    return require(probe && admitted == 4 && refused == 4 && budget.used() == 0,
                   "shared allocator copies must compete atomically and release on worker threads");
}

bool upstreamFailureReleasesAdmission() {
    RetainedMemoryBudget budget(256);
    FailingResource upstream;
    BudgetMemoryResource resource(budget, BudgetMemoryResource::Reclamation::forbidden, &upstream);
    bool failed = false;
    try {
        static_cast<void>(resource.allocate(64));
    } catch (const MemoryBudgetExceeded&) {
        return false;
    } catch (const std::bad_alloc&) {
        failed = true;
    }
    return require(
        failed && budget.used() == 0,
        "upstream failure must release admission and remain distinct from quota refusal");
}

class ReclaimBudget final : public RetainedMemoryBudget {
public:
    ReclaimBudget() : RetainedMemoryBudget(256), optionalStorage(tryReserve(maximum())) {}
    mutable std::optional<Reservation> optionalStorage;
    mutable std::size_t attempts{};

protected:
    bool reclaim(std::size_t) const override {
        ++attempts;
        optionalStorage.reset();
        return true;
    }
};

bool explicitReclamation() {
    ReclaimBudget budget;
    BudgetMemoryResource atomicOnly(budget);
    bool denied = false;
    try {
        static_cast<void>(atomicOnly.allocate(64));
    } catch (const MemoryBudgetExceeded&) {
        denied = true;
    }
    bool ok = require(denied && budget.attempts == 0,
                      "participant-locked admission must never invoke reclamation");
    {
        BudgetMemoryResource reclaiming(budget, BudgetMemoryResource::Reclamation::allowed);
        std::pmr::vector<std::byte> payload(&reclaiming);
        payload.resize(64);
        ok &= require(budget.attempts == 1 && budget.used() == payload.capacity(),
                      "query admission must be able to reclaim optional cached storage");
    }
    return ok && require(budget.used() == 0, "reclaimed query storage must not retain its lease");
}

bool concurrentJobsShareLimit() {
    RetainedMemoryBudget budget(2048);
    std::atomic_size_t admitted{};
    std::atomic_size_t refused{};
    std::barrier gate(8);
    {
        std::array<std::jthread, 8> workers;
        for (auto& worker : workers)
            worker = std::jthread([&] {
                BudgetMemoryResource scratch(budget);
                std::pmr::vector<std::byte> payload(&scratch);
                try {
                    payload.resize(512);
                    ++admitted;
                } catch (const MemoryBudgetExceeded&) {
                    ++refused;
                }
                gate.arrive_and_wait();
            });
    }
    return require(admitted == 4 && refused == 4 && budget.used() == 0,
                   "concurrent scratch resources must share one hard limit and release all bytes");
}

bool queryLifetimes() {
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    MultiDomainPlanner planner(NavigationTransitionGenerationSettings{}, budget);
    auto provider = std::make_shared<Provider>();
    provider->observedBudget = budget;
    if (!planner.registerProvider(provider))
        return false;
    const auto retainedBytes = budget->used();
    const auto route = planner.findPath({1, 1, 1}, {9, 1, 1});
    bool ok =
        require(route && provider->observedBytes > retainedBytes && provider->receivedBudget
                    && budget->used() == retainedBytes,
                "query metadata is charged during provider calls, not borrowed by returned routes");
    provider->fail = true;
    bool failed = false;
    try {
        static_cast<void>(planner.findPath({1, 1, 1}, {9, 1, 1}));
    } catch (const std::runtime_error&) {
        failed = true;
    }
    ok &= require(failed && budget->used() == retainedBytes,
                  "provider exceptions must unwind all query scratch");
    provider->fail = false;
    ok &= require(static_cast<bool>(planner.findPath({1, 1, 1}, {9, 1, 1}))
                      && budget->used() == retainedBytes,
                  "an exception must not poison subsequent queries");
    return ok;
}
} // namespace

int main() {
    bool ok = admissionBeforeProviderQuery();
    ok &= growthAndAlignment<std::pmr::vector>();
    ok &= growthAndAlignment<foundation_detail::BudgetVector>();
    ok &= upstreamFailureReleasesAdmission();
    ok &= objectAdmission();
    ok &= sharedObjectAdmission();
    ok &= concurrentSharedObjects();
    ok &= explicitReclamation();
    ok &= concurrentJobsShareLimit();
    ok &= queryLifetimes();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
