#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/controller_identifier_storage.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/schedule/controller_capture.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <exception>
#include <iostream>
#include <memory>
#include <type_traits>
#include <utility>

#include "physical_intent_fixture.h"

using namespace physical_intent_test;
namespace {
MovementController sourceController() {
    auto profile = Fixture::makeProfile();
    profile.domains = {navigation_domains::volume, navigation_domains::ground};
    profile.actions = {navigation_actions::jump, navigation_actions::guided};
    MovementController source(profile);
    Path path;
    path.points = {{{0, 0, 0}}, {{3, 0, 0}}};
    require(source.setMotionPlan(
                MotionPlan::buildConstrained(path, std::make_shared<Support>(), profile.radius)),
            "capture source plan");
    return source;
}
void exactQuotasAndReplacement() {
    auto source = sourceController();
    const auto bytes = motion_detail::controllerIdentifierStorage(source.agent()).value();
    require(bytes > 0, "identifier payload is nonempty");
    RetainedMemoryBudget local(bytes), shared(bytes);
    rgn::motion_detail::ControllerCapture capture;
    require(capture.capture(source, local, &shared), "exact dual quota capture");
    const auto* original = capture.operator->();
    const auto plan = capture->motionPlan()->sharedPath();
    source.braking(true);
    bool refused{};
    try {
        static_cast<void>(capture.capture(source, local, &shared));
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        refused = true;
    }
    require(refused && capture.operator->() == original && !capture->isBraking()
                && capture->motionPlan()->sharedPath() == plan && local.used() == bytes
                && shared.used() == bytes,
            "replacement charges coexistence and preserves the old capture on refusal");
    MovementController unsupported;
    RetainedMemoryBudget roomy(2 * bytes);
    require(!capture.capture(unsupported, roomy, &roomy) && capture.operator->() == original
                && roomy.used() == 0 && local.used() == bytes && shared.used() == bytes,
            "unsupported source rolls back both new leases without replacing old owner");
    RetainedMemoryBudget nextLocal(2 * bytes), nextShared(2 * bytes);
    require(capture.capture(source, nextLocal, &nextShared) && capture->isBraking()
                && local.used() == 0 && shared.used() == 0 && nextLocal.used() == bytes
                && nextShared.used() == bytes,
            "successful replacement transfers ownership and frees the old ledgers");
    require(capture.capture(*capture, nextLocal, &nextShared) && capture->isBraking()
                && capture->motionPlan()->sharedPath() == plan && nextLocal.used() == bytes
                && nextShared.used() == bytes,
            "self capture admits both identifier copies before replacing its source");
    capture.reset();
    require(!capture && nextLocal.used() == 0 && nextShared.used() == 0,
            "reset returns both quotas");
    for (bool outer : {false, true}) {
        RetainedMemoryBudget enough(bytes), shortQuota(bytes - 1);
        refused = false;
        try {
            static_cast<void>(capture.capture(
                source, outer ? enough : shortQuota, outer ? &shortQuota : &enough));
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            refused = true;
        }
        require(refused && !capture && enough.used() == 0 && shortQuota.used() == 0,
                "one byte short on either ledger refuses without retained credits");
    }
}
void movesAndImmutableBorrow() {
    auto source = sourceController();
    const auto bytes = motion_detail::controllerIdentifierStorage(source.agent()).value();
    RetainedMemoryBudget local(2 * bytes), shared(2 * bytes);
    rgn::motion_detail::ControllerCapture first, second;
    require(first.capture(source, local, &shared) && second.capture(source, local, &shared),
            "two captures admitted");
    const auto path = first->motionPlan()->sharedPath();
    first = std::move(second);
    // ControllerCapture move explicitly resets its source snapshot; inspect that postcondition.
    // NOLINTNEXTLINE(bugprone-use-after-move) -- Check guaranteed empty source.
    require(first && !second && local.used() == bytes && shared.used() == bytes,
            "move assignment frees old payload and transfers exactly one dual charge");
    rgn::motion_detail::ControllerCapture moved(std::move(first));
    // ControllerCapture move explicitly resets its source snapshot; inspect that postcondition.
    // NOLINTNEXTLINE(bugprone-use-after-move) -- Check guaranteed empty source.
    require(moved && !first && local.used() == bytes && shared.used() == bytes,
            "move construction empties its source without duplicating credits");
    const auto& stable = moved;
    static_assert(std::is_same_v<decltype(*stable), const MovementController&>);
    source.clear();
    require(stable->motionPlan()->sharedPath() == path && stable->hasPath(),
            "immutable borrowed controller survives host route release");
    moved.reset();
    require(local.used() == 0 && shared.used() == 0, "moved capture returns all credits");
    Fixture zeroIdentifiers;
    auto zeroProfile = zeroIdentifiers.profile;
    zeroProfile.domains = NavigationDomainSet::all();
    MovementController zeroSource(zeroProfile);
    require(zeroSource.setMotionPlan(requiredMotionPlan(zeroIdentifiers.controller)),
            "all-domains source stores no explicit identifiers");
    RetainedMemoryBudget zero(0);
    require(moved.capture(zeroSource, zero, nullptr) && zero.used() == 0,
            "zero identifier payload needs no artificial byte or outer ledger");
}
void destructionOrder() {
    auto source = sourceController();
    const auto bytes = motion_detail::controllerIdentifierStorage(source.agent()).value();
    RetainedMemoryBudget local(bytes), shared(bytes);
    bool released{}, chargedDuringRelease{};
    auto support = std::shared_ptr<Support>(new Support, [&](Support* value) {
        released = true;
        chargedDuringRelease = local.used() == bytes && shared.used() == bytes;
        delete value;
    });
    Path path;
    path.points = {{{0, 0, 0}}, {{3, 0, 0}}};
    require(
        source.setMotionPlan(MotionPlan::buildConstrained(path, support, source.agent().radius)),
        "destruction-order source");
    {
        rgn::motion_detail::ControllerCapture capture;
        require(capture.capture(source, local, &shared), "destruction-order capture");
        source.clear();
        support.reset();
        require(!released, "capture retains the last immutable support owner");
    }
    require(released && chargedDuringRelease && local.used() == 0 && shared.used() == 0,
            "controller graph is destroyed before either capture credit is released");
}
} // namespace
int main() {
    try {
        exactQuotasAndReplacement();
        movesAndImmutableBorrow();
        destructionOrder();
        std::cout << "Intent controller capture ownership contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
