#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/models/navigation_support_state.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/navigation/foundation/navigation_action.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>

namespace {
using namespace beyond_the_stars;

// Isolated executable: observe/fail ordinary C++ allocation without production fault hooks.
// Memcheck needs --soname-synonyms=somalloc=nouserintercepts to retain this injection shim
// while still checking its libc allocations; otherwise it bypasses the replacement new.
thread_local bool armed;
thread_local bool allocationFailed;
thread_local std::size_t ordinal;
thread_local std::size_t attempts;
thread_local std::size_t requestedBytes;

void arm(std::size_t failureOrdinal) {
    ordinal = failureOrdinal;
    attempts = 0;
    requestedBytes = 0;
    allocationFailed = false;
    armed = true;
}

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

struct Observations {
    bool accept{true};
    bool succeed{};
    bool registrySafe{true};
    std::size_t created{};
    std::size_t began{};
    std::size_t updated{};
    std::size_t cancelled{};
    std::size_t destroyed{};
};

class Handler final : public INavigationActionHandler {
public:
    Handler(Observations& observations, NavigationActionSystem& actions)
        : observations_(observations), actions_(actions) {
        ++observations_.created;
    }
    Handler(const Handler&) = delete;
    Handler& operator=(const Handler&) = delete;
    Handler(Handler&&) = delete;
    Handler& operator=(Handler&&) = delete;
    ~Handler() override {
        ++observations_.destroyed;
    }
    bool begin(const NavigationActionContext& context) noexcept override {
        observeRegistry(context);
        if (!observations_.accept)
            return false;
        ++observations_.began;
        return true;
    }
    NavigationActionStatus update(const NavigationActionContext& context, float) noexcept override {
        observeRegistry(context);
        ++observations_.updated;
        if (observations_.succeed)
            return NavigationActionStatus::succeeded;
        return context.traversal.constraint.guidePoints.size() == 4096
                   ? NavigationActionStatus::running
                   : NavigationActionStatus::failed;
    }
    void cancel(const NavigationActionContext& context) noexcept override {
        observeRegistry(context);
        ++observations_.cancelled;
    }

private:
    void observeRegistry(const NavigationActionContext& context) noexcept {
        static_cast<void>(actions_.activeCount());
        observations_.registrySafe &= !actions_.unregisterHandler(context.traversal.action)
                                      && !actions_.cancel(context.execution);
    }
    Observations& observations_;
    NavigationActionSystem& actions_;
};

TransitionTraversal traversal() {
    TransitionTraversal value;
    value.transition = 1;
    value.action = NavAction::fromName("test.action-lifecycle");
    value.constraint.guidePoints.resize(4096, Vec3{1, 2, 3});
    return value;
}

bool factoryFailure() {
    Observations observations;
    NavigationActionSystem actions;
    bool shouldThrow = true;
    const auto action = traversal().action;
    if (!actions.registerHandler(action,
                                 {[&]() -> std::unique_ptr<INavigationActionHandler> {
                                      // A factory must be able to reenter read-only registry
                                      // operations.
                                      static_cast<void>(actions.activeCount());
                                      if (shouldThrow)
                                          throw std::runtime_error("factory rejected construction");
                                      return std::make_unique<Handler>(observations, actions);
                                  },
                                  1}))
        return false;
    bool threw = false;
    try {
        static_cast<void>(actions.begin(1, traversal(), {}));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    shouldThrow = false;
    observations.accept = false;
    const auto rejected = actions.begin(2, traversal(), {});
    observations.accept = true;
    const auto retried = actions.begin(3, traversal(), {});
    bool ok = require(threw && !rejected && retried && actions.activeCount() == 1
                          && observations.registrySafe,
                      "a throwing factory must release capacity for the next action");
    if (retried)
        ok &= actions.cancel(*retried) && actions.release(*retried);
    return require(actions.unregisterHandler(action), "failed begin must not pin registration")
           && ok;
}

bool allocationSweep(bool external) {
    std::size_t failures = 0;
    for (std::size_t failureOrdinal = 0; failureOrdinal < 64; ++failureOrdinal) {
        Observations observations;
        auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
        NavigationActionSystem actions(budget);
        auto value = traversal();
        const auto action = value.action;
        const auto registration =
            external ? NavigationActionRegistration::external()
                     : NavigationActionRegistration{
                           [&] { return std::make_unique<Handler>(observations, actions); }, 1};
        if (!actions.registerHandler(action, registration))
            return false;
        std::optional<NavigationActionExecutionId> id;
        bool threw = false;
        arm(failureOrdinal);
        try {
            id = actions.begin(1, value, {});
        } catch (const std::bad_alloc&) {
            threw = true;
        }
        armed = false;
        if (id && (!actions.cancel(*id) || !actions.release(*id)))
            return false;
        bool ok = require(actions.activeCount() == 0 && actions.unregisterHandler(action),
                          "allocation failure must release capacity and leave no published action");
        ok &= require(budget->used() == 0,
                      "allocation failure or release must return the execution's memory charge");
        ok &= require(observations.began == observations.cancelled,
                      "a begun callback must be cancelled if publication allocation fails");
        ok &= require(observations.created == observations.destroyed && observations.registrySafe,
                      "failed or released actions must not retain their handler");
        if (!ok)
            return false;
        if (!actions.registerHandler(action, registration))
            return false;
        const auto retry = actions.begin(2, traversal(), {});
        if (!retry || !actions.cancel(*retry) || !actions.release(*retry))
            return false;
        if (!allocationFailed) {
            std::cout << (external ? "external" : "callback")
                      << "_begin_failure_points=" << failures << '\n';
            return require(!threw && id && failures >= 2,
                           "allocation sweep must cover preparation and publication, then succeed");
        }
        if (!threw || id)
            return false;
        ++failures;
    }
    return false;
}

bool allocationFreeCallbacks() {
    Observations observations;
    NavigationActionSystem actions;
    const auto action = traversal().action;
    if (!actions.registerHandler(
            action, {[&] { return std::make_unique<Handler>(observations, actions); }, 1}))
        return false;
    const auto id = actions.begin(1, traversal(), {});
    if (!id)
        return false;
    bool threw = false;
    NavigationActionStatus status{};
    arm(0);
    try {
        status = actions.update(*id, {}, 0.05F);
    } catch (const std::bad_alloc&) {
        threw = true;
    }
    armed = false;
    std::cout << "callback_update_allocations=" << attempts << " bytes=" << requestedBytes << '\n';
    bool ok =
        require(!threw && attempts == 0 && status == NavigationActionStatus::running,
                "updating a guided action must borrow its immutable traversal without allocation");
    arm(0);
    bool cancelled = false;
    try {
        cancelled = actions.cancel(*id);
    } catch (const std::bad_alloc&) {
        threw = true;
    }
    armed = false;
    ok &= require(!threw && cancelled && attempts == 0 && actions.release(*id)
                      && observations.updated == 1 && observations.cancelled == 1
                      && observations.registrySafe,
                  "cancellation must remain possible without allocating a copied rail");
    return ok;
}

bool retainedExecutions(bool external) {
    Observations observations;
    auto budget = std::make_shared<RetainedMemoryBudget>(1'000'000);
    NavigationActionSystem actions(budget);
    auto value = traversal();
    const auto registration =
        external ? NavigationActionRegistration::external()
                 : NavigationActionRegistration{
                       [&] { return std::make_unique<Handler>(observations, actions); }, 1};
    if (!actions.registerHandler(value.action, registration))
        return false;
    auto occupied = budget->tryReserve(budget->maximum());
    bool rejected = false;
    arm(0);
    try {
        static_cast<void>(actions.begin(1, value, {}));
    } catch (const std::bad_alloc&) {
        rejected = true;
    }
    armed = false;
    bool ok = require(rejected && attempts == 0 && actions.activeCount() == 0
                          && observations.created == 0,
                      "exhausted budget must reject before rail/state allocation or publication");
    occupied.reset();
    const auto id = actions.begin(2, value, {});
    if (!id)
        return false;
    const auto charged = budget->used();
    ok &= require(charged >= value.constraint.guidePoints.size() * sizeof(Vec3)
                      && actions.cancel(*id) && budget->used() == charged,
                  "terminal execution must retain its rail charge until release");
    {
        NavigationActionSystem other(budget);
        if (!other.registerHandler(value.action, NavigationActionRegistration::external()))
            return false;
        occupied = budget->tryReserve(budget->maximum() - budget->used());
        rejected = false;
        try {
            static_cast<void>(other.begin(3, value, {}));
        } catch (const std::bad_alloc&) {
            rejected = true;
        }
        ok &= require(occupied && rejected,
                      "independent registries must contend for the same memory budget");
        occupied.reset();
        if (!other.begin(4, value, {}))
            return false;
        ok &= require(budget->used() == 2 * charged,
                      "same payload must have the same admission cost across registries");
    }
    ok &= require(budget->used() == charged,
                  "system destruction must release only its outstanding payload charges");
    ok &= require(actions.release(*id) && budget->used() == 0,
                  "releasing terminal execution must release its exact payload charge");
    return ok;
}
} // namespace

// NOLINTBEGIN(cppcoreguidelines-no-malloc): fault-injection replacement must not recurse into new.
// Keep replacement allocation boundaries visible to GCC: inlining a malloc-backed delete into
// make_shared otherwise triggers a mismatched-new-delete false positive for this legal pair.
#if defined(__GNUC__)
    #define BTS_ACTION_TEST_NOINLINE [[gnu::noinline]]
#else
    #define BTS_ACTION_TEST_NOINLINE
#endif
BTS_ACTION_TEST_NOINLINE
void* operator new(std::size_t bytes) {
    if (armed) {
        requestedBytes += bytes;
        if (attempts++ == ordinal) {
            allocationFailed = true;
            armed = false;
            throw std::bad_alloc{};
        }
    }
    if (void* memory = std::malloc(bytes == 0 ? 1 : bytes))
        return memory;
    throw std::bad_alloc{};
}
BTS_ACTION_TEST_NOINLINE void operator delete(void* memory) noexcept {
    std::free(memory);
}
BTS_ACTION_TEST_NOINLINE void operator delete(void* memory, std::size_t) noexcept {
    std::free(memory);
}
#undef BTS_ACTION_TEST_NOINLINE
// NOLINTEND(cppcoreguidelines-no-malloc)

namespace {
bool landingSupportAdmission() {
    bool ok = true;
    for (const bool external : {false, true}) {
        for (const bool required : {false, true}) {
            for (const auto support : {NavigationSupportState::unknown,
                                       NavigationSupportState::unsupported,
                                       NavigationSupportState::supported}) {
                for (const bool expire : {false, true}) {
                    Observations observations;
                    observations.succeed = true;
                    NavigationActionSystem actions;
                    auto registration = NavigationActionRegistration::external(1, 1.0F, required);
                    if (!external) {
                        registration.mode = NavigationActionExecutionMode::callback;
                        registration.factory = [&] {
                            return std::make_unique<Handler>(observations, actions);
                        };
                    }
                    const auto transition = traversal();
                    ok &= require(actions.registerHandler(transition.action, registration),
                                  "landing policy registration must succeed");
                    const auto id = actions.begin(1, transition, {});
                    if (!id)
                        return false;
                    const auto captured = actions.execution(*id);
                    ok &= require(captured && captured->requireLandingSupport == required,
                                  "execution must capture its landing admission policy");
                    if (external) {
                        ok &= require(
                            actions.completeExternal(*id, 1, NavigationActionStatus::succeeded),
                            "acknowledgement must queue without consuming contact");
                        ok &= require(actions.execution(*id)->status
                                          == NavigationActionStatus::running,
                                      "acknowledgement must wait for a fresh observation");
                    }
                    const auto expected = expire ? NavigationActionStatus::timedOut
                                          : required && support != NavigationSupportState::supported
                                              ? NavigationActionStatus::invalidLanding
                                              : NavigationActionStatus::succeeded;
                    ok &=
                        require(actions.update(*id, {}, expire ? 1.0F : 0.1F, support) == expected,
                                "fresh support admission must apply to callbacks and external "
                                "actions after timeout");
                    ok &= require(actions.activeCount() == 0 && actions.release(*id),
                                  "terminal landing admission must return execution capacity");
                }
            }
        }
    }
    return ok;
}
bool isolatedExternalSnapshot() {
    NavigationActionSystem live;
    const auto transition = traversal();
    if (!live.registerHandler(transition.action, NavigationActionRegistration::external(2, 5)))
        return false;
    const auto id = live.begin(1, transition, {});
    if (!id || live.update(*id, {}, .25F) != NavigationActionStatus::running
        || !live.completeExternal(*id, 1, NavigationActionStatus::succeeded))
        return false;
    NavigationActionSystem copy;
    bool ok = require(live.snapshotExternalTo(copy, *id), "external playback capture");
    ok &= require(copy.execution(*id)->elapsedSeconds == .25F
                      && copy.update(*id, {}, .25F) == NavigationActionStatus::succeeded,
                  "copy preserves elapsed time and queued acknowledgement");
    ok &= require(live.execution(*id)->status == NavigationActionStatus::running
                      && live.execution(*id)->elapsedSeconds == .25F,
                  "playback must not consume live lifecycle");
    ok &= require(!live.snapshotExternalTo(copy, *id), "nonempty destination is not overwritten");
    NavigationActionSystem empty;
    ok &= require(!live.snapshotExternalTo(empty, 9999), "unknown execution must be rejected");
    ok &= require(!live.snapshotExternalTo(live, *id), "cannot snapshot into self");
    NavigationActionSystem callbacks;
    Observations observations;
    NavigationActionRegistration registration;
    registration.factory = [&]() { return std::make_unique<Handler>(observations, callbacks); };
    ok &= require(callbacks.registerHandler(transition.action, std::move(registration)),
                  "callback registration");
    ok &= require(!callbacks.snapshotExternalTo(empty, std::nullopt) && observations.created == 0
                      && empty.activeCount() == 0,
                  "capture must not invoke or copy live callback executors");

    return ok;
}

} // namespace

int main() {
    bool ok = factoryFailure();
    ok &= allocationSweep(false);
    ok &= allocationSweep(true);
    ok &= allocationFreeCallbacks();
    ok &= retainedExecutions(false);
    ok &= retainedExecutions(true);
    ok &= landingSupportAdmission();
    ok &= isolatedExternalSnapshot();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
