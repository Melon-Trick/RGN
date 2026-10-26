#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/motion_plan_support.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/motion/trajectory/smoothing_strategy.h>
#include <rgn/navigation/foundation/navigation_action.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_domain_route.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {
using namespace rgn;

struct FittingReleaseFacts {
    unsigned released{}, proposals{};
    long budgetReferences{};
};
class FittingReleaseWitness final {
public:
    FittingReleaseWitness(FittingReleaseFacts& facts, std::weak_ptr<RetainedMemoryBudget> budget)
        : facts_(facts), budget_(std::move(budget)) {}
    ~FittingReleaseWitness() {
        ++facts_.released;
        facts_.budgetReferences = budget_.use_count();
    }
    FittingReleaseWitness(const FittingReleaseWitness&) = delete;
    FittingReleaseWitness& operator=(const FittingReleaseWitness&) = delete;
    FittingReleaseWitness(FittingReleaseWitness&&) = delete;
    FittingReleaseWitness& operator=(FittingReleaseWitness&&) = delete;

private:
    FittingReleaseFacts& facts_;
    std::weak_ptr<RetainedMemoryBudget> budget_;
};
enum class FittingOwnerCase {
    invalidSource,
    throwingOracle,
    success
};
class FittingOwnerConstraint final : public TrajectoryConstraint {
public:
    FittingOwnerConstraint(SmoothingSettings& smoothing,
                           std::shared_ptr<RetainedMemoryBudget>& budget,
                           FittingOwnerCase mode)
        : smoothing_(smoothing), budget_(budget), mode_(mode) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 101, 1};
    }
    bool contains(Vec3 point) const override {
        // The caller drops BOTH handles from the first foreign callback.
        // Only the build's parameter/pin may keep their owners alive.
        smoothing_.strategy.reset();
        budget_.reset();
        return point.finite() && mode_ != FittingOwnerCase::invalidSource;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float) const override {
        if (mode_ == FittingOwnerCase::throwingOracle)
            throw std::runtime_error("fitting lifetime oracle sentinel");
        return a.finite() && b.finite();
    }

private:
    SmoothingSettings& smoothing_;
    std::shared_ptr<RetainedMemoryBudget>& budget_;
    FittingOwnerCase mode_;
};
bool fittingOwnerLifetimes() {
    for (const auto mode : {FittingOwnerCase::invalidSource,
                            FittingOwnerCase::throwingOracle,
                            FittingOwnerCase::success}) {
        FittingReleaseFacts facts;
        auto budget = std::make_shared<RetainedMemoryBudget>(4 * 1024 * 1024);
        const std::weak_ptr<RetainedMemoryBudget> observed = budget;
        SmoothingSettings smoothing;
        {
            const auto witness = std::make_shared<FittingReleaseWitness>(facts, observed);
            smoothing.strategy = std::make_shared<const SmoothingStrategy>(
                [witness, &facts](const SmoothingContext&, std::span<Vec3>) {
                    ++facts.proposals;
                    return true;
                });
        }
        FittingOwnerConstraint constraint(smoothing, budget, mode);
        Path path;
        path.points = {{{0, 0, 0}}, {{2, 0, 0}}};
        try {
            const auto result =
                NavigationTrajectory::build(path, constraint, {}, smoothing, budget);
            if ((mode == FittingOwnerCase::success) != static_cast<bool>(result)
                || mode == FittingOwnerCase::throwingOracle)
                return false;
            if (result && (facts.released != 0 || !result.trajectory->valid()))
                return false;
            if (!result && result.status != NavigationTrajectoryBuildStatus::invalidPath)
                return false;
        } catch (const std::runtime_error& error) {
            if (mode != FittingOwnerCase::throwingOracle
                || std::string_view(error.what()) != "fitting lifetime oracle sentinel")
                throw;
        }
        const long expectedReferences = mode == FittingOwnerCase::success ? 1 : 0;
        if (facts.released != 1 || facts.budgetReferences != expectedReferences
            || !observed.expired() || budget || smoothing.strategy
            || facts.proposals != (mode == FittingOwnerCase::invalidSource ? 0U : 1U))
            return false;
    }
    std::cout << "fitting_owner_lifetimes=3\n";
    return true;
}

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

std::shared_ptr<const NavigationCorridorSnapshot> quad(float x, std::uint64_t source) {
    auto result = std::make_shared<NavigationCorridorSnapshot>();
    result->domain = navigation_domains::ground;
    result->source = source;
    result->vertices = {{x, 0, 0}, {x + 4, 0, 0}, {x + 4, 4, 0}, {x, 4, 0}};
    result->triangles = {{{0, 1, 2}}, {{0, 2, 3}}};
    result->cells = {{source, 0, 4, 4, 0, 2, false}};
    result->bakedAgentRadius = 0.3F;
    result->bakedAgentHeight = 2;
    return result;
}


bool coalescedFittingFailure() {
    MultiDomainPathResult route;
    route.query.status = PathStatus::success;
    route.query.path.points = {{{1, 2, 0}}, {{3.5F, 2, 0}}, {{4.5F, 2, 0}}, {{6, 2, 0}}};
    route.query.path.topology = {{0, 1, quad(0, 1)}, {2, 3, quad(3, 2)}};
    route.segments = {{1, navigation_domains::ground, 0, 3}};
    std::size_t proposals{};
    MotionPlanSettings settings;
    settings.smoothing.strategy = std::make_shared<const SmoothingStrategy>(
        [&proposals](const SmoothingContext&, std::span<Vec3>) { ++proposals; return false; });
    const auto direct = MotionPlan::buildGround(route.query.path, .3F, 1.8F, settings);
    bool ok = require(direct.status() == MotionPlanStatus::fittingFailed && direct.constraint()
                          && !direct.trajectory(),
                      "a rejected curve keeps discrete selected-union evidence");
    proposals = 0;
    const auto composed = MotionPlan::buildRoute(route, .3F, 1.8F, settings);
    ok &= require(composed.status() == MotionPlanStatus::fittingFailed
                      && composed.segmentCount() == 1 && composed.constraint()
                      && !composed.trajectory() && composed.fittingStatus() == direct.fittingStatus()
                      && composed.path().points.size() == route.query.path.points.size()
                      && composed.path().topology.size() == 2 && proposals == 1,
                  "composition must retain one complete discrete fallback, never omit its connector");
    proposals = 0;
    auto exhausted = settings;
    exhausted.maximumCorridorTriangles = 3;
    ok &= require(MotionPlan::buildRoute(route, .3F, 1.8F, exhausted).segmentCount() == 0
                      && proposals == 0,
                  "invalid union quota must refuse before proposing a curve");
    ok &= require(MotionPlan::buildRoute(route, .4F, 1.8F, settings).segmentCount() == 0
                      && proposals == 0,
                  "failed fitting cannot enlarge the baked body");
    auto gap = route;
    gap.query.path.topology.back().geometry = NavigationCorridorView{quad(4.25F, 2)};
    ok &= require(MotionPlan::buildRoute(gap, .3F, 1.8F, settings).segmentCount() == 0
                      && proposals == 0,
                  "fallback must not bridge disconnected surface snapshots");
    auto ledger = std::make_shared<RetainedMemoryBudget>(1);
    const auto refused = MotionPlan::buildRoute(route, .3F, 1.8F, settings, {}, {}, ledger);
    ok &= require(refused.status() == MotionPlanStatus::budgetExceeded
                      && refused.segmentCount() == 0 && ledger->used() == 0 && proposals == 0,
                  "fallback never bypasses retained admission or spends new curve credits");
    return ok;
}

enum class LedgerEdit {
    unchanged,
    release,
    replace
};

// The geometry is immutable. Only the external caller's ownership handle is
// reseated; its original ledger remains observable through our independent copy.
class LedgerCallbackConstraint final : public TrajectoryConstraint {
public:
    LedgerCallbackConstraint(std::shared_ptr<RetainedMemoryBudget>& caller, LedgerEdit edit)
        : observed(caller), caller_(&caller), edit_(edit) {}
    TrajectoryConstraintStamp stamp() const override {
        editCaller();
        return {navigation_domains::volume, 91, 1};
    }
    bool contains(Vec3 point) const override {
        editCaller();
        return point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float) const override {
        return from.finite() && to.finite();
    }
    std::shared_ptr<RetainedMemoryBudget> observed;

private:
    std::shared_ptr<RetainedMemoryBudget>* caller_;
    LedgerEdit edit_;
    mutable bool edited_{};
    void editCaller() const {
        if (edited_)
            return;
        edited_ = true;
        if (edit_ == LedgerEdit::release)
            caller_->reset();
        else if (edit_ == LedgerEdit::replace)
            *caller_ =
                std::make_shared<RetainedMemoryBudget>(std::numeric_limits<std::size_t>::max());
    }
};

bool curveLedgerContract(const Path& path, LedgerEdit edit, std::size_t maximum, bool fits) {
    auto ledger = std::make_shared<RetainedMemoryBudget>(maximum);
    auto support = std::make_shared<LedgerCallbackConstraint>(ledger, edit);
    bool success{}, refused{}, charged{};
    try {
        const auto curve = NavigationTrajectory::build(path, *support, {}, {}, ledger);
        success = curve && curve.trajectory->valid();
        charged = support->observed->used() > 0;
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        refused = true;
    }
    return require(success == fits && refused != fits && (!fits || charged)
                       && support->observed->used() == 0,
                   "callbacks must preserve the complete fitter ledger and last-owner release");
}

bool ledgerCallbackVariant(float scale, LedgerEdit edit, std::size_t maximum, bool fits) {
    MultiDomainPathResult route;
    route.query.status = PathStatus::success;
    route.query.path.points = {{{0, 0, 0}}, {{scale, 0, 0}}, {{scale, scale, 0}}};
    route.segments = {{7, navigation_domains::volume, 0, 2}};
    auto routeLedger = std::make_shared<RetainedMemoryBudget>(maximum);
    auto routeSupport = std::make_shared<LedgerCallbackConstraint>(routeLedger, edit);
    auto plan = MotionPlan::buildRoute(
        route,
        0.3F,
        1.8F,
        {},
        {},
        [&](NavProviderId, const Path&) { return routeSupport; },
        routeLedger);
    bool ok = true;
    if (fits) {
        auto leaf = plan.segment(0);
        auto alias = leaf ? leaf->sharedPath() : nullptr;
        ok &= require(leaf && leaf->trajectory() && alias && routeSupport->observed->used() > 0,
                      "callbacks must preserve admitted plans on the originally selected ledger");
        plan = {};
        leaf.reset();
        ok &= require(alias && routeSupport->observed->used() > 0,
                      "the exported source alias must preserve its original admission");
        alias.reset();
        ok &= require(routeSupport->observed->used() == 0,
                      "last alias release must free all original-ledger charges");
    } else {
        ok &= require(plan.status() == MotionPlanStatus::budgetExceeded && plan.segmentCount() == 0
                          && plan.path().empty() && routeSupport->observed->used() == 0,
                      "callbacks must not disable or replace the retained plan ledger");
    }
    ok &= curveLedgerContract(route.query.path, edit, maximum, fits);
    return ok;
}

bool ledgerCallbackContracts() {
    bool ok = true;
    for (const float scale : {0.125F, 1.F, 16.F})
        for (const auto edit : {LedgerEdit::unchanged, LedgerEdit::release, LedgerEdit::replace})
            for (const bool fits : {false, true})
                ok &= ledgerCallbackVariant(scale, edit, fits ? 1024 * 1024 : 1, fits);
    return ok;
}

bool constrainedMemoryVariant(float scale, LedgerEdit edit, SmoothingMode mode) {
    Path path;
    path.points = {{{0, 0, 0}}, {{scale, 0, 0}}, {{scale, scale, 0}}};
    MotionPlanSettings settings;
    settings.smoothing.mode = mode;
    auto ledger = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    auto support = std::make_shared<LedgerCallbackConstraint>(ledger, edit);
    auto plan = MotionPlan::buildConstrained(path, support, 0.3F, settings, ledger);
    const bool linear = mode == SmoothingMode::linear;
    bool ok = require(
        plan.status() == (linear ? MotionPlanStatus::discrete : MotionPlanStatus::certifiedProvider)
            && support->observed->used() > 0,
        "whole-construction admission must retain the selected ledger");
    auto alias = plan.sharedPath();
    const std::weak_ptr<const Path> retired = alias;
    const auto independent = motion_detail::MotionPlanSupportAccess::retain(plan);
    ok &= require(independent && independent.get() == plan.constraint(),
                  "retained support has the exact borrowed support identity");
    const auto held = support->observed->used();
    plan = {};
    ok &= require(alias && support->observed->used() == held,
                  "prepared source aliases must preserve all plan and curve charges");
    alias.reset();
    ok &= require(retired.expired() && support->observed->used() == 0
                      && independent->contains(path.points.front().position),
                  "independent live support releases source/curve and all plan charges");
    MultiDomainPathResult route;
    route.query.status = PathStatus::success;
    route.query.path = path;
    route.segments = {{7, navigation_domains::volume, 0, path.points.size() - 1}};
    auto wrapper = MotionPlan::buildRoute(
        route, .3F, 1.8F, settings, {}, [support](NavProviderId, const Path&) { return support; });
    const std::weak_ptr<const Path> wrapperSource = wrapper.sharedPath();
    const auto wrappedSupport = motion_detail::MotionPlanSupportAccess::retain(wrapper);
    ok &= require(wrapper.segmentCount() == 1 && wrappedSupport.get() == independent.get(),
                  "singleton provider wrapper retains only the exact leaf support");
    wrapper = {};
    ok &= require(wrapperSource.expired() && wrappedSupport->contains(path.points.front().position),
                  "independent support outlives the singleton wrapper without pinning it");
    return ok;
}

bool constrainedMemoryRefusals(float scale) {
    Path path;
    path.points = {{{0, 0, 0}}, {{scale, 0, 0}}, {{scale, scale, 0}}};
    auto ledger = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    auto support = std::make_shared<LedgerCallbackConstraint>(ledger, LedgerEdit::unchanged);
    MotionPlanSettings linear;
    linear.smoothing.mode = SmoothingMode::linear;
    auto sourceOnly = MotionPlan::buildConstrained(path, support, 0.3F, linear, ledger);
    const auto inputBytes = ledger->used();
    bool ok = require(sourceOnly.status() == MotionPlanStatus::discrete && inputBytes > 0,
                      "linear preparation must admit the owner and adopted input");
    sourceOnly = {};
    for (const auto limit : {std::size_t{1}, inputBytes}) {
        auto limited = std::make_shared<RetainedMemoryBudget>(limit);
        auto refusal = MotionPlan::buildConstrained(path, support, 0.3F, {}, limited);
        ok &= require(refusal.status() == MotionPlanStatus::budgetExceeded && refusal.path().empty()
                          && refusal.segmentCount() == 0 && limited->used() == 0
                          && !motion_detail::MotionPlanSupportAccess::retain(refusal),
                      "owner and in-fit exhaustion must roll back without executable payload");
    }
    auto curve = MotionPlan::buildConstrained(path, support, 0.3F, {}, ledger);
    ok &= require(curve.trajectory()
                      && ledger->used()
                             == inputBytes - pathOwnedStorageBytes(path)
                                    + curve.trajectory()->ownedStorageBytes(),
                  "certified preparation must release only its destroyed duplicate source");
    const auto retained = ledger->used();
    auto pressure = ledger->tryReserve(ledger->maximum() - retained * 2 + 1);
    auto refused = MotionPlan::buildConstrained(path, support, 0.3F, {}, ledger);
    ok &= require(pressure && refused.status() == MotionPlanStatus::budgetExceeded
                      && curve.trajectory() && curve.trajectory()->valid()
                      && ledger->used() == retained + pressure->bytes(),
                  "a shared construction cap must reject a second plan and preserve the first");
    pressure.reset();
    auto second = MotionPlan::buildConstrained(path, support, 0.3F, {}, ledger);
    ok &= require(second.trajectory() && ledger->used() == retained * 2,
                  "released preparation pressure must admit another retained plan");
    return ok;
}

bool constrainedMemoryContracts() {
    bool ok = true;
    for (const float scale : {0.125F, 1.F, 16.F}) {
        ok &= constrainedMemoryRefusals(scale);
        for (const auto edit : {LedgerEdit::unchanged, LedgerEdit::release, LedgerEdit::replace})
            for (const auto mode : {SmoothingMode::linear,
                                    SmoothingMode::cubicHermite,
                                    SmoothingMode::naturalCubicSpline,
                                    SmoothingMode::coordinateSearchHermite,
                                    SmoothingMode::gradientDescentNaturalSpline})
                ok &= constrainedMemoryVariant(scale, edit, mode);
    }
    return ok;
}

class RefusingConstraint final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        throw foundation_detail::MemoryBudgetExceeded{};
    }
    bool contains(Vec3) const override {
        return true;
    }
    bool permitsSegment(Vec3, Vec3, float) const override {
        return true;
    }
};

bool constrainedHostRefusalContracts() {
    Path path;
    path.points = {{{0, 0, 0}}, {{1, 0, 0}}};
    auto support = std::make_shared<RefusingConstraint>();
    auto ledger = std::make_shared<RetainedMemoryBudget>(1024 * 1024);
    bool ok = true;
    for (const bool bounded : {false, true}) {
        try {
            auto plan = bounded ? MotionPlan::buildConstrained(path, support, 0.3F, {}, ledger)
                                : MotionPlan::buildConstrained(path, support, 0.3F);
            ok &= require(bounded && plan.status() == MotionPlanStatus::budgetExceeded
                              && plan.path().empty() && ledger->used() == 0,
                          "only explicit construction admission translates a host refusal");
        } catch (const foundation_detail::MemoryBudgetExceeded&) {
            ok &= require(!bounded && ledger->used() == 0,
                          "ordinary construction must preserve the host exception and rollback");
        }
    }
    return ok;
}
} // namespace

int main() {
    using namespace rgn;
    bool ok = require(fittingOwnerLifetimes(), "fitting strategy and ledger release ordering");
    ok &= coalescedFittingFailure();
    ok &= ledgerCallbackContracts();
    ok &= constrainedMemoryContracts();
    ok &= require(!motion_detail::MotionPlanSupportAccess::retain(MotionPlan{}),
                  "an empty plan has no retained support");
    ok &= constrainedHostRefusalContracts();
    MultiDomainPathResult route;
    route.query.status = PathStatus::success;
    route.query.path.points = {{{1, 1, 0}}, {{3, 1, 0}}, {{7, 1, 0}}, {{9, 1, 0}}};
    route.query.path.topology = {{0, 1, quad(0, 11)}, {2, 3, quad(6, 12)}};
    route.segments = {{1, navigation_domains::ground, 0, 1}, {2, navigation_domains::ground, 2, 3}};
    TransitionTraversal departure;
    departure.transition = 17;
    departure.fromProvider = 1;
    departure.toProvider = 2;
    departure.action = NavAction::fromName("test.jump");
    departure.pathPointIndex = 2;
    departure.userData = 23;
    departure.constraint.motion = NavigationTransitionMotion::guided;
    departure.constraint.maximumSpeed = 4;
    departure.constraint.guidePoints = {{3, 1, 0}, {5, 1, 2}, {7, 1, 0}};
    route.transitions = {departure};
    auto plan = MotionPlan::buildRoute(route, 0.3F, 1.8F);
    ok &= require(plan.status() == MotionPlanStatus::composite && plan.segmentCount() == 2
                      && !plan.trajectory() && !plan.constraint() && !plan.fittingStatus()
                      && !motion_detail::MotionPlanSupportAccess::retain(plan),
                  "a composite must not present a fictitious certificate across an action");
    const auto first = plan.segment(0);
    const auto second = plan.segment(1);
    ok &= require(first && second && first->status() == MotionPlanStatus::certifiedGround
                      && second->status() == MotionPlanStatus::certifiedGround,
                  "all continuous provider spans must be fitted before publication");
    ok &=
        require(plan.departure(0) && plan.departure(0)->userData == departure.userData
                    && plan.departure(0)->constraint.guidePoints == departure.constraint.guidePoints
                    && !plan.departure(1) && !plan.segment(2) && !plan.segmentRange(2),
                "departures must preserve identity, constraints, guide points and range bounds");
    ok &= require(plan.segmentRange(1)->firstPathPoint == 2 && second->path().points.size() == 2
                      && second->path().topology.front().firstPathPoint == 0,
                  "source route indices and leaf-local indices must remain distinct");
    MovementController controller;
    auto budget = std::make_shared<RetainedMemoryBudget>(std::numeric_limits<std::size_t>::max());
    auto retainedQuery = route.query.path;
    ok &= require(retainPathCorridors(retainedQuery, *budget) && budget->sharedPayloadCount() == 2,
                  "query admission must retain both immutable provider corridors");
    auto admitted = MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, {}, {}, budget);
    const auto bytes = budget->used();
    auto copied = admitted;
    auto exportedLeaf = admitted.segment(0);
    ok &= require(admitted.status() == MotionPlanStatus::composite && bytes > 0
                      && budget->sharedPayloadCount() == 2 && budget->used() == bytes
                      && exportedLeaf && exportedLeaf->trajectory(),
                  "plan copies and leaf views must share admission without charging twice");
    if (admitted.path().topology.empty()) {
        ok &= require(false, "admitted composite must preserve query topology");
    } else {
        const auto& queryOwner = retainedQuery.topology.front().geometry.snapshot;
        const auto& planOwner = admitted.path().topology.front().geometry.snapshot;
        ok &= require(!queryOwner.owner_before(planOwner) && !planOwner.owner_before(queryOwner),
                      "query and prepared plan must share the very same admitted corridor owner");
    }
    retainedQuery = {};
    ok &=
        require(exportedLeaf && controller.setMotionPlan(*exportedLeaf)
                    && &controller.path() == &exportedLeaf->path()
                    && controller.path().points.data() == exportedLeaf->path().points.data()
                    && budget->used() == bytes,
                "controller activation must share the admitted plan path without copying buffers");
    admitted = {};
    copied = {};
    ok &= require(budget->used() > 0 && budget->used() < bytes && budget->sharedPayloadCount() == 1,
                  "an exported leaf keeps only its own charge after its parent dies");
    exportedLeaf.reset();
    ok &= require(
        budget->used() > 0 && budget->sharedPayloadCount() == 1
            && controller.update(MovementState{{1, 1, 0}}, 0.05F).valid,
        "the controller must keep plan admission and geometry alive after external release");
    controller.clear();
    ok &= require(budget->used() == 0 && budget->sharedPayloadCount() == 0,
                  "last leaf owner must release its curve/path and shared corridor admission");
    auto tooSmall = std::make_shared<RetainedMemoryBudget>(bytes - 1);
    auto rejected = MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, {}, {}, tooSmall);
    ok &= require(rejected.status() == MotionPlanStatus::budgetExceeded
                      && rejected.segmentCount() == 0 && rejected.path().empty()
                      && !rejected.trajectory() && tooSmall->used() == 0
                      && !controller.setMotionPlan(rejected),
                  "partial admission must roll back and never expose an executable plan");
    ok &= require(!controller.setMotionPlan(plan),
                  "a standalone controller must never walk through a composite action");
    route.transitions.front().toProvider = 99;
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F).status() == MotionPlanStatus::invalid,
                  "unmatched provider/action identities must fail before fitting");
    route.transitions.front() = departure;
    route.transitions.front().traversalCost = std::numeric_limits<float>::quiet_NaN();
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F).segmentCount() == 0,
                  "non-finite action costs must not enter a published plan");
    route.transitions.front() = departure;
    QueryControl cancelled;
    cancelled.cancellationFlag = std::make_shared<std::atomic_bool>(true);
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, cancelled).segmentCount() == 0,
                  "cancelled preparation must never publish a partial plan");
    QueryControl expired;
    expired.deadline = std::chrono::steady_clock::now();
    ok &= require(MotionPlan::buildRoute(route, 0.3F, 1.8F, {}, expired).segmentCount() == 0,
                  "expired preparation must never publish a partial plan");
    route = {};
    plan = {};
    ok &= require(first && first->trajectory() && first->trajectory()->sample(0) && second
                      && second->trajectory() && second->trajectory()->sample(0),
                  "provider captures must survive destruction of the source route and parent plan");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
