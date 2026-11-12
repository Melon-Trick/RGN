// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation_profile.h"
#include "regional_input.h"
#include "movement/trajectory.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <algorithm>
#include <array>
#include <vector>

namespace rgn_java {
using namespace rgn;
static_assert(sizeof(std::size_t) == sizeof(uint64_t));

Vec3 vector(RgnVec3 value) noexcept {
    return {value.x, value.y, value.z};
}
RgnVec3 wire(Vec3 value) noexcept {
    return {value.x, value.y, value.z};
}
SourceRevision revision(RgnRevision value) noexcept {
    return {value.identity, value.revision};
}
bool valid(RgnState value) noexcept {
    return value.hasSupport <= 1 && value.reserved == 0;
}
MovementState state(RgnState value) noexcept {
    return {vector(value.position),
            vector(value.velocity),
            value.hasSupport ? std::optional{MovementSupport{value.support}} : std::nullopt,
            value.hostState};
}
RgnState wire(const MovementState& value) noexcept {
    return {wire(value.position),
            wire(value.velocity),
            value.support ? value.support->value : 0,
            value.hostState,
            value.support ? 1U : 0U,
            0};
}
constexpr std::array upAxes{GroundUpAxis::positiveX,
                            GroundUpAxis::positiveY,
                            GroundUpAxis::positiveZ,
                            GroundUpAxis::negativeX,
                            GroundUpAxis::negativeY,
                            GroundUpAxis::negativeZ};
constexpr std::array metrics{MovementMetric::spatial, MovementMetric::gravityPlane};
std::optional<GroundUpAxis> groundUpAxis(uint32_t value) noexcept {
    return value < upAxes.size() ? std::optional{upAxes[value]} : std::nullopt;
}
constexpr std::array contacts{MovementContact::continuousSupport,
                              MovementContact::endpointSupport,
                              MovementContact::takeoffAndLanding};
constexpr std::array endpoints{
    EndpointSupport::any, EndpointSupport::required, EndpointSupport::forbidden};
constexpr std::array strategies{searchAlgorithms::aStar, searchAlgorithms::dijkstra};

RgnPhase wire(const MovementCandidate& candidate) noexcept {
    const auto& request = candidate.request();
    const auto& program = candidate.program();
    const auto model = candidate.modelRevision();
    const auto contact = std::ranges::find(contacts, program.contact) - contacts.begin();
    return {wire(request.initial),
            wire(request.terminal),
            {model.identity, model.revision},
            request.duration,
            program.cost,
            static_cast<uint32_t>(contact),
            0,
            wire(program.initialVelocityChange),
            wire(program.terminalVelocityChange),
            program.extension};
}

RgnStatus wire(SearchSourceStatus value) noexcept {
    using enum SearchSourceStatus;
    switch (value) {
        case ready:
            return rgnReady;
        case missingData:
            return rgnMissingData;
        case unsupported:
            return rgnUnsupported;
        case invalid:
            return rgnInvalid;
        case workLimit:
            return rgnWorkLimit;
        case memoryLimit:
        case stateLimit:
            return rgnMemoryLimit;
        case stale:
            return rgnStale;
        case allocationFailure:
            return rgnAllocationFailure;
        case callbackFailure:
            return rgnCallbackFailure;
        case numericRange:
            return rgnNumericRange;
    }
    return rgnNativeFailure;
}
RgnStatus wire(MovementStatus value) noexcept {
    using enum MovementStatus;
    switch (value) {
        case ready:
            return rgnReady;
        case refused:
            return rgnRefused;
        case unsupported:
            return rgnUnsupported;
        case invalidInput:
        case invalidSettings:
            return rgnInvalid;
        case stale:
            return rgnStale;
        case workLimit:
            return rgnWorkLimit;
        case phaseLimit:
        case memoryLimit:
            return rgnMemoryLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case callbackFailure:
            return rgnCallbackFailure;
        case numericRange:
            return rgnNumericRange;
        case missingData:
            return rgnMissingData;
    }
    return rgnNativeFailure;
}
MovementStatus movementCallbackStatus(RgnStatus status) noexcept {
    switch (status) {
        case rgnReady:
            return MovementStatus::ready;
        case rgnCollision:
        case rgnRefused:
            return MovementStatus::refused;
        case rgnUnsupported:
            return MovementStatus::unsupported;
        case rgnInvalid:
            return MovementStatus::invalidInput;
        case rgnStale:
            return MovementStatus::stale;
        case rgnWorkLimit:
            return MovementStatus::workLimit;
        case rgnMemoryLimit:
            return MovementStatus::memoryLimit;
        case rgnAllocationFailure:
            return MovementStatus::allocationFailure;
        case rgnNumericRange:
            return MovementStatus::numericRange;
        case rgnMissingData:
            return MovementStatus::missingData;
        default:
            return MovementStatus::callbackFailure;
    }
}

RgnStatus wire(GroundBuildStatus value) noexcept {
    using enum GroundBuildStatus;
    switch (value) {
        case built:
            return rgnReady;
        case empty:
            return rgnNoPath;
        case invalidInput:
        case invalidSettings:
            return rgnInvalid;
        case precisionLoss:
        case numericRange:
            return rgnNumericRange;
        case workLimit:
            return rgnWorkLimit;
        case cellLimit:
        case temporaryMemoryLimit:
        case retainedMemoryLimit:
            return rgnMemoryLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case resourceFailure:
        case backendFailure:
            return rgnNativeFailure;
        case reentrant:
            return rgnReentrant;
    }
    return rgnNativeFailure;
}
RgnStatus wire(const NavigationProblem& problem) noexcept {
    using enum NavigationIssue;
    switch (problem.issue) {
        case none:
            return rgnReady;
        case invalidSettings:
        case invalidInput:
            return rgnInvalid;
        case source:
            return problem.source == SearchSourceStatus::ready ? rgnInvalid : wire(problem.source);
        case movement:
            return problem.movement == MovementStatus::ready ? rgnNativeFailure
                                                             : wire(problem.movement);
        case stale:
            return rgnStale;
        case workLimit:
            return rgnWorkLimit;
        case memoryLimit:
            return rgnMemoryLimit;
        case allocationFailure:
            return rgnAllocationFailure;
        case callbackFailure:
            return rgnCallbackFailure;
        case unsupported:
            return rgnUnsupported;
        case strategy:
            switch (problem.strategy) {
                case SearchCreationStatus::unknownStrategy:
                    return rgnUnsupported;
                case SearchCreationStatus::allocationFailure:
                    return rgnAllocationFailure;
                case SearchCreationStatus::callbackFailure:
                    return rgnCallbackFailure;
                case SearchCreationStatus::ready:
                case SearchCreationStatus::invalidFactory:
                    return rgnNativeFailure;
            }
            return rgnNativeFailure;
        case search:
        case path:
            return rgnNativeFailure;
    }
    return rgnNativeFailure;
}
RgnStatus wire(const NavigationReport& report) noexcept {
    if (report.phase == NavigationPhase::planning)
        return rgnPlanning;
    if (report.phase == NavigationPhase::ready)
        return rgnReady;
    if (report.phase == NavigationPhase::cancelled)
        return rgnCancelled;
    if (report.problem.issue != NavigationIssue::search)
        return wire(report.problem);
    return wire(report.search.status);
}

RgnStatus wire(SearchStatus value) noexcept {
    using enum SearchStatus;
    switch (value) {
        case noPath:
            return rgnNoPath;
        case missingData:
            return rgnMissingData;
        case unsupported:
            return rgnUnsupported;
        case invalidSource:
            return rgnInvalid;
        case workLimit:
            return rgnWorkLimit;
        case memoryLimit:
        case stateLimit:
        case frontierLimit:
            return rgnMemoryLimit;
        case stale:
            return rgnStale;
        case allocationFailure:
            return rgnAllocationFailure;
        case callbackFailure:
            return rgnCallbackFailure;
        case numericRange:
            return rgnNumericRange;
        default:
            return rgnNativeFailure;
    }
}

HostWorld::HostWorld(RgnGroundHost host, RgnRevision revision, RgnVec3 gravity) noexcept
    : host_(host), revision_(rgn_java::revision(revision)), gravity_(vector(gravity)) {}
bool HostWorld::publish(SourceRevision next) noexcept {
    if (next.identity != revision_.identity || next.revision <= revision_.revision)
        return false;
    revision_ = next;
    return true;
}
SourceRevision HostWorld::revision() const noexcept {
    return revision_;
}
Vec3 HostWorld::gravity() const noexcept {
    return gravity_;
}
SearchSourceStatus HostWorld::sample(const GroundMesh& mesh,
                                     uint32_t polygon,
                                     Vec3 local,
                                     GroundStateSink& sink,
                                     WorkContext& context) {
    using enum SearchSourceStatus;
    const auto world = mesh.frame().toWorld(local);
    if (!world)
        return numericRange;
    if (!context.work.consume(1))
        return workLimit;
    const auto point = wire(*world);
    RgnState output{};
    uint64_t work{};
    const auto status = host_.sample(
        host_.user, polygon, &point, &output, context.work.limit() - context.work.used(), &work);
    if (!context.work.consume(work))
        return workLimit;
    switch (status) {
        case rgnReady:
            return valid(output) && sink.offer(state(output)) ? ready : invalid;
        case rgnAbsent:
            return ready;
        case rgnUnsupported:
            return unsupported;
        case rgnStale:
            return stale;
        case rgnMissingData:
            return missingData;
        case rgnWorkLimit:
            return workLimit;
        default:
            return callbackFailure;
    }
}
MovementBodyCheck HostWorld::validate(const MovementCandidate& candidate,
                                      MovementTrajectory& trajectory,
                                      WorkContext& context) {
    using enum MovementStatus;
    const auto result = [&](MovementStatus status, MovementRefusal refusal = {}) {
        return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, revision_};
    };
    if (!context.work.consume(1))
        return result(workLimit);
    const auto enclosure = trajectory.bounds(0, trajectory.duration());
    if (enclosure.status != ready || !enclosure.bounds)
        return result(enclosure.status == ready ? invalidInput : enclosure.status);
    if (TrajectoryScope::busy())
        return result(callbackFailure);
    const TrajectoryScope borrowed(trajectory, candidate, revision_, context);
    if (!borrowed.token())
        return result(numericRange);
    const auto phase = wire(candidate);
    const RgnBounds bounds{wire(enclosure.bounds->minimum()), wire(enclosure.bounds->maximum())};
    uint64_t work{};
    const auto callbackStatus = host_.validate(host_.user,
                                               candidate.request().body.value,
                                               &phase,
                                               &bounds,
                                               borrowed.token(),
                                               context.work.limit() - context.work.used(),
                                               &work);
    if (!context.work.consume(work))
        return result(workLimit);
    const auto status = borrowed.outcome(callbackStatus);
    switch (status) {
        case rgnReady:
            return result(ready);
        case rgnCollision:
            return result(refused, MovementRefusal::collision);
        case rgnRefused:
            return result(refused, MovementRefusal::capability);
        case rgnUnsupported:
            return result(unsupported);
        case rgnStale:
            return result(stale);
        case rgnMissingData:
            return result(missingData);
        case rgnWorkLimit:
            return result(workLimit);
        case rgnMemoryLimit:
            return result(memoryLimit);
        case rgnAllocationFailure:
            return result(allocationFailure);
        case rgnNumericRange:
            return result(numericRange);
        case rgnInvalid:
            return result(invalidInput);
        default:
            return result(callbackFailure);
    }
}

namespace {
thread_local bool active{};
}
CallGuard::CallGuard() noexcept : previous_(active) {
    active = true;
}
CallGuard::~CallGuard() {
    // O(1) time/storage per scope; nested native services retain the enclosing
    // downcall's callback protection. No allocation or counter overflow.
    active = previous_;
}
bool CallGuard::busy() noexcept {
    return active;
}

RgnStatus access(const RgnPlan* plan) noexcept {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!plan)
        return rgnInvalid;
    return plan->owner == std::this_thread::get_id() ? rgnReady : rgnWrongThread;
}
} // namespace rgn_java

using namespace rgn;
using namespace rgn_java;

RgnPlan::RgnPlan(RgnGroundHost host,
                 const RgnGroundInput& input,
                 const NavigationConfiguration* profile)
    : worldStorage(std::in_place_type<rgn_java::HostWorld>, host, input.world, input.gravity),
      work(input.work), executionSettings(profile ? profile->values().execution
                                                  : MovementExecutionSettings{input.positionError,
                                                                              input.velocityError,
                                                                              input.timeError,
                                                                              input.maximumStep,
                                                                              input.samplingBytes}),
      checks(profile ? profile->values().checks
                     : MovementChecks{input.checkBytes, input.positionError, input.velocityError}) {
}

RgnPlan::RgnPlan(std::shared_ptr<rgn_java::HostWorld> world,
                 const RgnGroundInput& input,
                 const NavigationConfiguration* profile)
    : worldStorage(std::move(world)), work(input.work),
      executionSettings(profile ? profile->values().execution
                                : MovementExecutionSettings{input.positionError,
                                                            input.velocityError,
                                                            input.timeError,
                                                            input.maximumStep,
                                                            input.samplingBytes}),
      checks(profile ? profile->values().checks
                     : MovementChecks{input.checkBytes, input.positionError, input.velocityError}) {
}

RgnPlan::RgnPlan(std::shared_ptr<rgn_java::HostWorld> world,
                 uint64_t maximumWork,
                 const NavigationConfiguration& profile)
    : worldStorage(std::move(world)), work(maximumWork),
      executionSettings(profile.values().execution), checks(profile.values().checks) {}

const MovementSequence* RgnPlan::prepared() const noexcept {
    if (incremental)
        return incremental->session->prepared();
    return plan ? plan->prepared() : declared.get();
}

RgnStatus rgn_java::planReport(RgnPlanReport& out, const RgnPlan& plan, RgnStatus status) noexcept {
    const auto work = plan.regionalWork ? plan.regionalWork->used()
                      : plan.incremental && plan.incremental->repairWork
                          ? plan.incremental->repairWork->used()
                          : plan.work.used();
    out = {work, 0, 0, 0, status, 0};
    if (const auto* sequence = plan.prepared()) {
        out.phases = sequence->phases().size();
        out.cost = sequence->cost();
        out.duration = sequence->duration();
    }
    return status;
}
MovementCreation
rgn_java::makeModel(const RgnMove& item,
                    std::optional<double> controlAcceleration,
                    const std::shared_ptr<const MovementPoseSampler>& pose) noexcept {
    return movementBuilder(item, controlAcceleration).build(revision(item.model), pose);
}

MovementBuilder rgn_java::movementBuilder(const RgnMove& item,
                                          std::optional<double> controlAcceleration) noexcept {
    const auto contact = movementContact(item.contact);
    if (item.metric >= metrics.size() || !contact || item.endpoints >= endpoints.size())
        return {};
    return MovementBuilder()
        .kinematics({item.speed, item.acceleration, item.range, item.maximumDuration},
                    metrics[item.metric])
        .objective({item.costPerSecond, item.fixedCost, item.priority})
        .contacts(*contact, endpoints[item.endpoints])
        .velocityTransfer(std::nullopt)
        .controlAcceleration(controlAcceleration);
}
std::optional<MovementContact> rgn_java::movementContact(uint32_t value) noexcept {
    return value < contacts.size() ? std::optional{contacts[value]} : std::nullopt;
}

std::string_view rgn_java::strategyKey(uint32_t value) noexcept {
    return value < strategies.size() ? strategies[value] : std::string_view{};
}

NavigationConfigurationResult rgn_java::configuration(const NavigationSettings& settings,
                                                      RgnRevision request) {
    const auto key = revision(request);
    auto maximumKeyBytes = settings.strategy.size();
    if (settings.smoothing) {
        for (const auto& strategy : settings.smoothing->strategies())
            maximumKeyBytes = std::max(maximumKeyBytes, strategy.size());
    }
    return NavigationConfigurationBuilder()
        .common(settings, key)
        .requestPolicy({})
        .resolve(key, maximumKeyBytes);
}

RgnStatus rgn_java::openResolvedPlan(RgnPlan& plan,
                                     NavigationBuilder& builder,
                                     const NavigationConfiguration& configuration,
                                     MovementBody body,
                                     RgnRevision request,
                                     RgnState initial,
                                     RgnState terminal) {
    const SearchRegistry search;
    auto built = builder.configuration(configuration)
                     .search(search)
                     .open(agent(body).from(state(initial)).goal(state(terminal)),
                           revision(request),
                           plan.work,
                           *std::pmr::new_delete_resource());
    if (!built.plan)
        return wire(built.problem);
    plan.plan = std::move(built.plan);
    return wire(plan.plan->report());
}

RgnStatus rgn_java::finishPlanning(RgnPlan& plan,
                                   NavigationBuilder& builder,
                                   const NavigationSettings& settings,
                                   MovementBody body,
                                   RgnRevision request,
                                   RgnState initial,
                                   RgnState terminal,
                                   NavigationOpenOptions options) {
    auto resolved = configuration(settings, request, plan.work, options.common);
    if (!resolved.configuration)
        return options.common && options.common->following ? configurationStatus(resolved.status)
                                                           : rgnInvalid;
    return openResolvedPlan(
        plan, builder, *resolved.configuration, body, request, initial, terminal);
}

GroundBuildResult rgn_java::buildGroundGeometry(const RgnGroundInput& input,
                                                SourceRevision source,
                                                std::span<const RgnTriangle> triangles,
                                                WorkBudget& work,
                                                std::pmr::memory_resource& memory,
                                                const GroundMesh* resident,
                                                bool topologyReuse) {
    const auto bounds =
        Aabb::fromCorners(vector(input.localBounds.minimum), vector(input.localBounds.maximum));
    if (!bounds || input.up >= upAxes.size())
        return {GroundBuildStatus::invalidInput, {}, {}};
    const auto meshSettings = GroundSettings{input.cellSize,
                                             input.cellHeight,
                                             input.bodyHeight,
                                             input.bodyRadius,
                                             input.climb,
                                             input.slopeDegrees,
                                             input.contourErrorCells,
                                             input.edgeLengthCells,
                                             input.minimumRegionCells,
                                             input.mergeRegionCells,
                                             input.verticesPerPolygon,
                                             input.inputError};
    // O(T) time and temporary conversion payload for T triangles. The
    // caller preflights input bytes/work and owns the encompassing resource.
    std::pmr::vector<Triangle> geometry(&memory);
    geometry.reserve(triangles.size());
    for (const auto& item : triangles)
        geometry.push_back({vector(item.a), vector(item.b), vector(item.c)});
    if (topologyReuse)
        return RecastGroundBuilder().buildWithTopologyReuse(
            {geometry, {vector(input.origin), upAxes[input.up]}, *bounds, source},
            meshSettings,
            {input.meshTemporaryBytes, input.meshRetainedBytes, input.meshCells},
            work,
            memory,
            resident);
    return RecastGroundBuilder().build(
        {geometry, {vector(input.origin), upAxes[input.up]}, *bounds, source},
        meshSettings,
        {input.meshTemporaryBytes, input.meshRetainedBytes, input.meshCells},
        work,
        memory);
}

namespace {
RgnStatus prepareGroundMesh(RgnPlan& plan,
                            const RgnGroundInput& input,
                            std::span<const RgnTriangle> triangles) {
    if (!valid(input.initial) || !valid(input.terminal) || !plan.world().gravity().finite())
        return rgnInvalid;
    auto mesh = buildGroundGeometry(
        input, revision(input.world), triangles, plan.work, *std::pmr::new_delete_resource());
    if (!mesh.mesh)
        return wire(mesh.status);
    plan.mesh = std::move(mesh.mesh);
    return rgnReady;
}
} // namespace

RgnStatus rgn_java::buildGroundInputs(RgnPlan& plan,
                                      const RgnGroundInput& input,
                                      std::span<const RgnTriangle> triangles,
                                      std::span<const RgnMove> moves,
                                      std::vector<MovementChoice>& choices,
                                      const std::shared_ptr<const MovementPoseSampler>& pose) {
    if (const auto status = prepareGroundMesh(plan, input, triangles); status != rgnReady)
        return status;
    choices.reserve(moves.size());
    for (const auto& item : moves) {
        const auto model = makeModel(item, std::nullopt, pose);
        if (!model.model)
            return wire(model.status);
        choices.push_back({model.model, item.generationDistance, {&item.duration, 1}});
    }
    return rgnReady;
}

NavigationSettings rgn_java::groundSettings(const RgnPlan& plan,
                                            const RgnGroundInput& input,
                                            std::string_view strategy) {
    auto settings = groundSettings(input, strategy);
    settings.checks = plan.checks;
    settings.execution = plan.executionSettings;
    return settings;
}

NavigationSettings rgn_java::groundSettings(const RgnGroundInput& input,
                                            std::string_view strategy) {
    return {std::string(strategy),
            {input.searchStates, input.queueEntries, input.searchBytes},
            {input.checkBytes, input.positionError, input.velocityError},
            {input.sequencePhases, input.sequenceScratchBytes, input.sequenceBytes},
            {input.positionError,
             input.velocityError,
             input.timeError,
             input.maximumStep,
             input.samplingBytes},
            input.pathBytes};
}

bool rgn_java::groundInputWithinLimits(const RgnGroundInput& input,
                                       uint64_t triangleCount,
                                       uint64_t moveCount) noexcept {
    // Fixed native input/choice payloads are bounded before conversion;
    // movementChoices also bounds the number of separately allocated models.
    // The kernel separately accounts its retained choices and search state.
    return moveCount <= input.movementChoices
           && triangleCount <= input.inputBytes / sizeof(Triangle)
           && moveCount
                  <= (input.inputBytes - triangleCount * sizeof(Triangle)) / sizeof(MovementChoice);
}

namespace {
NavigationBuilder groundBuilder(RgnPlan& plan, const RgnGroundInput& input) {
    NavigationBuilder builder;
    builder.body({input.body}, plan.world())
        .ground(*plan.mesh,
                plan.world(),
                {input.edgeSpacing, input.projectionDistance},
                {input.sourceStates, input.sourceBytes});
    return builder;
}

RgnStatus build(RgnPlan& plan,
                const RgnGroundInput& input,
                std::span<const RgnTriangle> triangles,
                std::span<const RgnMove> moves,
                NavigationOpenOptions options) {
    const auto strategy = strategyKey(input.strategy);
    if (strategy.empty())
        return rgnInvalid;
    auto settings = groundSettings(plan, input, strategy);
    if (const auto status = configureOptions(settings, options, plan.work); status != rgnReady)
        return status;
    if (options.oriented)
        plan.world().configureFollowing(options.oriented->live);
    std::vector<MovementChoice> choices;
    if (const auto status = buildGroundInputs(
            plan, input, triangles, moves, choices, followingPoseSampler(options));
        status != rgnReady)
        return status;
    auto builder = groundBuilder(plan, input);
    builder.movements(choices);
    return finishPlanning(plan,
                          builder,
                          settings,
                          {input.body},
                          input.request,
                          input.initial,
                          input.terminal,
                          options);
}
RgnStatus checkAnchor(RgnPlan& plan,
                      RgnValidateGroundAnchor validate,
                      void* user,
                      uint64_t body,
                      const RgnState& anchor) {
    if (!plan.work.consume(1))
        return rgnWorkLimit;
    uint64_t charged{};
    const auto status =
        validate(user, body, &anchor, plan.work.limit() - plan.work.used(), &charged);
    if (!plan.work.consume(charged))
        return rgnWorkLimit;
    switch (status) {
        case rgnReady:
        case rgnInvalid:
        case rgnRefused:
        case rgnCollision:
        case rgnUnsupported:
        case rgnMissingData:
        case rgnStale:
        case rgnWorkLimit:
            return status;
        default:
            return rgnCallbackFailure;
    }
}

RgnStatus openGroundPlan(const RgnGroundInput* input,
                         const RgnTriangle* triangles,
                         uint64_t triangleCount,
                         const RgnMove* moves,
                         uint64_t moveCount,
                         const RgnGroundHost* host,
                         std::optional<RgnValidateGroundAnchor> anchor,
                         NavigationOpenOptions options,
                         RgnPlan** handle,
                         RgnPlanReport* output,
                         const NavigationConfiguration* profile = nullptr,
                         const RgnOrientedFollowingHost* following = nullptr) {
    if (CallGuard::busy())
        return rgnReentrant;
    if (!handle || !output)
        return rgnInvalid;
    *handle = nullptr;
    *output = {};
    if (!input || !triangles || !triangleCount || (!profile && (!moves || !moveCount)) || !host
        || !host->sample || !host->validate || (anchor && !*anchor))
        return output->status = rgnInvalid;
    if (profile
        && !allowsRoutingDomain(profile->values().routingDomains, NavigationSourceDomain::ground))
        return output->status = rgnUnsupported;
    if (!groundInputWithinLimits(*input, triangleCount, moveCount))
        return output->status = rgnMemoryLimit;
    const CallGuard call;
    try {
        auto plan = std::make_unique<RgnPlan>(*host, *input, profile);
        if (!plan->work.consume(triangleCount) || !plan->work.consume(moveCount))
            return planReport(*output, *plan, rgnWorkLimit);
        if (anchor) {
            const auto initial = state(input->initial), terminal = state(input->terminal);
            if (!valid(input->initial) || !valid(input->terminal) || !initial.position.finite()
                || !initial.velocity.finite() || !terminal.position.finite()
                || !terminal.velocity.finite())
                return planReport(*output, *plan, rgnInvalid);
            auto checked = checkAnchor(*plan, *anchor, host->user, input->body, input->initial);
            if (checked == rgnReady && initial != terminal)
                checked = checkAnchor(*plan, *anchor, host->user, input->body, input->terminal);
            if (checked != rgnReady)
                return planReport(*output, *plan, checked);
        }
        RgnStatus status;
        if (profile) {
            if (following)
                plan->world().configureFollowing(*following);
            status = prepareGroundMesh(*plan, *input, {triangles, triangleCount});
            if (status == rgnReady) {
                auto builder = groundBuilder(*plan, *input);
                status = openResolvedPlan(*plan,
                                          builder,
                                          *profile,
                                          {input->body},
                                          input->request,
                                          input->initial,
                                          input->terminal);
            }
        } else {
            status = build(*plan, *input, {triangles, triangleCount}, {moves, moveCount}, options);
        }
        planReport(*output, *plan, status);
        if (status == rgnReady || status == rgnPlanning)
            *handle = plan.release();
        return status;
    } catch (const std::bad_alloc&) {
        return output->status = rgnAllocationFailure;
    } catch (...) {
        return output->status = rgnNativeFailure;
    }
}
} // namespace

RgnGroundInput rgn_java::profileGroundInput(const RgnGroundProfileRequest& request,
                                            const RgnGroundProfileSource& source,
                                            const NavigationConfiguration& configuration) noexcept {
    RgnGroundInput input{};
    applyProfilePhysics(input, configuration);
    input.edgeSpacing = source.edgeSpacing;
    input.projectionDistance = source.projectionDistance;
    input.sourceStates = source.sourceStates;
    input.sourceBytes = source.sourceBytes;
    input.world = request.world;
    input.request = request.request;
    input.origin = request.origin;
    input.gravity = request.gravity;
    input.localBounds = request.localBounds;
    input.initial = request.initial;
    input.terminal = request.terminal;
    input.body = request.body;
    input.up = request.up;
    input.cellSize = request.cellSize;
    input.cellHeight = request.cellHeight;
    input.bodyHeight = request.bodyHeight;
    input.bodyRadius = request.bodyRadius;
    input.climb = request.climb;
    input.inputError = request.inputError;
    input.slopeDegrees = request.slopeDegrees;
    input.contourErrorCells = request.contourErrorCells;
    input.edgeLengthCells = request.edgeLengthCells;
    input.minimumRegionCells = request.minimumRegionCells;
    input.mergeRegionCells = request.mergeRegionCells;
    input.verticesPerPolygon = request.verticesPerPolygon;
    input.work = request.work;
    input.inputBytes = request.inputBytes;
    input.meshTemporaryBytes = request.meshTemporaryBytes;
    input.meshRetainedBytes = request.meshRetainedBytes;
    input.meshCells = request.meshCells;
    return input;
}

RgnStatus rgnNavigationProfileOpenGround(const RgnNavigationProfile* profile,
                                         const RgnGroundProfileSource* source,
                                         const RgnGroundProfileRequest* request,
                                         const RgnTriangle* triangles,
                                         uint64_t triangleCount,
                                         const RgnGroundHost* host,
                                         RgnValidateGroundAnchor anchor,
                                         RgnPlan** handle,
                                         RgnPlanReport* report) {
    return rgnNavigationProfileOpenGroundWithOrientation(
        profile, source, request, triangles, triangleCount, host, anchor, nullptr, handle, report);
}

RgnStatus rgnNavigationProfileOpenGroundWithOrientation(const RgnNavigationProfile* profile,
                                                        const RgnGroundProfileSource* source,
                                                        const RgnGroundProfileRequest* request,
                                                        const RgnTriangle* triangles,
                                                        uint64_t triangleCount,
                                                        const RgnGroundHost* host,
                                                        RgnValidateGroundAnchor anchor,
                                                        const RgnOrientedFollowingHost* following,
                                                        RgnPlan** handle,
                                                        RgnPlanReport* report) {
    const auto status = access(profile);
    if (status != rgnReady)
        return refuseProfileOpen(status, handle, report);
    if (const auto bound = profileFollowingStatus(*profile, following); bound != rgnReady)
        return refuseProfileOpen(bound, handle, report);
    if (!request || request->reserved || !source
        || !validProfileGroundSpacing(source->edgeSpacing, source->projectionDistance))
        return refuseProfileOpen(rgnInvalid, handle, report);
    const auto input = profileGroundInput(*request, *source, profile->value.configuration);
    return openGroundPlan(&input,
                          triangles,
                          triangleCount,
                          nullptr,
                          0,
                          host,
                          anchor ? std::optional{anchor} : std::nullopt,
                          nullptr,
                          handle,
                          report,
                          &profile->value.configuration,
                          following);
}

RgnStatus rgnGroundProfileOpen(const RgnGroundProfile* profile,
                               const RgnGroundProfileRequest* request,
                               const RgnTriangle* triangles,
                               uint64_t triangleCount,
                               const RgnGroundHost* host,
                               RgnValidateGroundAnchor anchor,
                               RgnPlan** handle,
                               RgnPlanReport* report) {
    return rgnNavigationProfileOpenGround(profile ? &profile->resolved : nullptr,
                                          profile ? &profile->source : nullptr,
                                          request,
                                          triangles,
                                          triangleCount,
                                          host,
                                          anchor,
                                          handle,
                                          report);
}

uint32_t rgnAbiVersion(void) {
    return rgnAbiCurrent;
}
RgnStatus rgnGroundPlan(const RgnGroundInput* input,
                        const RgnTriangle* triangles,
                        uint64_t triangleCount,
                        const RgnMove* moves,
                        uint64_t moveCount,
                        const RgnGroundHost* host,
                        RgnPlan** handle,
                        RgnPlanReport* output) {
    return openGroundPlan(input,
                          triangles,
                          triangleCount,
                          moves,
                          moveCount,
                          host,
                          std::nullopt,
                          nullptr,
                          handle,
                          output);
}
RgnStatus rgnGroundPlanChecked(const RgnGroundInput* input,
                               const RgnTriangle* triangles,
                               uint64_t triangleCount,
                               const RgnMove* moves,
                               uint64_t moveCount,
                               const RgnGroundHost* host,
                               RgnValidateGroundAnchor anchor,
                               RgnPlan** handle,
                               RgnPlanReport* output) {
    return openGroundPlan(
        input, triangles, triangleCount, moves, moveCount, host, anchor, nullptr, handle, output);
}
RgnStatus rgnGroundPlanWithSmoothing(const RgnGroundInput* input,
                                     const RgnTriangle* triangles,
                                     uint64_t triangleCount,
                                     const RgnMove* moves,
                                     uint64_t moveCount,
                                     const RgnGroundHost* host,
                                     RgnValidateGroundAnchor anchor,
                                     const RgnSmoothingSettings* smoothing,
                                     RgnPlan** handle,
                                     RgnPlanReport* output) {
    const RgnNavigationOptions options{smoothing, nullptr};
    return openGroundPlan(input,
                          triangles,
                          triangleCount,
                          moves,
                          moveCount,
                          host,
                          anchor ? std::optional{anchor} : std::nullopt,
                          &options,
                          handle,
                          output);
}

RgnStatus rgnGroundPlanWithOptions(const RgnGroundInput* input,
                                   const RgnTriangle* triangles,
                                   uint64_t triangleCount,
                                   const RgnMove* moves,
                                   uint64_t moveCount,
                                   const RgnGroundHost* host,
                                   RgnValidateGroundAnchor anchor,
                                   const RgnNavigationOptions* options,
                                   RgnPlan** handle,
                                   RgnPlanReport* output) {
    return openGroundPlan(input,
                          triangles,
                          triangleCount,
                          moves,
                          moveCount,
                          host,
                          anchor ? std::optional{anchor} : std::nullopt,
                          options,
                          handle,
                          output);
}

RgnStatus rgnGroundPlanWithOrientedFollowing(const RgnGroundInput* input,
                                             const RgnTriangle* triangles,
                                             uint64_t triangleCount,
                                             const RgnMove* moves,
                                             uint64_t moveCount,
                                             const RgnGroundHost* host,
                                             RgnValidateGroundAnchor anchor,
                                             const RgnOrientedFollowingOptions* options,
                                             RgnPlan** handle,
                                             RgnPlanReport* output) {
    return openGroundPlan(input,
                          triangles,
                          triangleCount,
                          moves,
                          moveCount,
                          host,
                          anchor ? std::optional{anchor} : std::nullopt,
                          options,
                          handle,
                          output);
}

RgnStatus rgnGroundPlanWithAvoidingFollowing(const RgnGroundInput* input,
                                             const RgnTriangle* triangles,
                                             uint64_t triangleCount,
                                             const RgnMove* moves,
                                             uint64_t moveCount,
                                             const RgnGroundHost* host,
                                             RgnValidateGroundAnchor anchor,
                                             const RgnAvoidingFollowingOptions* options,
                                             RgnPlan** handle,
                                             RgnPlanReport* output) {
    return openGroundPlan(input,
                          triangles,
                          triangleCount,
                          moves,
                          moveCount,
                          host,
                          anchor ? std::optional{anchor} : std::nullopt,
                          options,
                          handle,
                          output);
}
RgnStatus rgnPlanAdvance(RgnPlan* plan, uint64_t expansions, RgnPlanReport* output) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!output || plan->execution
        || (!plan->plan && !plan->incremental && !plan->declared && !plan->regionalAttempt))
        return rgnInvalid;
    const CallGuard call;
    try {
        if (plan->regionalAttempt)
            return planReport(*output, *plan, updateRegionalAttempt(*plan, expansions));
        if (plan->incremental)
            return planReport(
                *output, *plan, wire(plan->incremental->session->advance(expansions)));
        return planReport(
            *output, *plan, plan->plan ? wire(plan->plan->advance(expansions)) : rgnReady);
    } catch (const std::bad_alloc&) {
        return planReport(*output, *plan, rgnAllocationFailure);
    } catch (...) {
        return planReport(*output, *plan, rgnNativeFailure);
    }
}
RgnStatus rgnPlanCancel(RgnPlan* plan, RgnPlanReport* output) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (!output || plan->execution)
        return rgnInvalid;
    if (!plan->plan || plan->incremental || plan->regionalAttempt)
        return rgnUnsupported;
    const CallGuard call;
    plan->plan->cancel();
    planReport(*output, *plan, wire(plan->plan->report()));
    return rgnReady;
}
RgnStatus rgnPlanPhase(RgnPlan* plan, uint64_t index, RgnPhase* phase) {
    const auto status = access(plan);
    if (status != rgnReady || !phase)
        return status == rgnReady ? rgnInvalid : status;
    const auto* sequence = plan->prepared();
    if (!sequence || index >= sequence->phases().size())
        return rgnAbsent;
    *phase = wire(sequence->phases()[index].candidate);
    return rgnReady;
}
RgnStatus rgnPlanDestroy(RgnPlan* plan) {
    const auto status = access(plan);
    if (status != rgnReady)
        return status;
    if (plan->execution && plan->execution->report().authority != ExecutionAuthority::notOwned)
        return rgnAuthorityUnresolved;
    if (plan->incremental) {
        const auto& owner = *plan->incremental->session;
        const auto report = owner.execution();
        if (owner.pending() || (report && report->authority != ExecutionAuthority::notOwned))
            return rgnAuthorityUnresolved;
    }
    const CallGuard call;
    delete plan;
    return rgnReady;
}
