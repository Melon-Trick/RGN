// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <source_location>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
constexpr uint64_t bytes = 65536, credits = 1000000;
void require(bool value, std::source_location at = std::source_location::current()) {
    if (!value)
        throw std::runtime_error("prepared movement line " + std::to_string(at.line()));
}
RgnState state(double x) {
    return {{x, 0, 0}, {1, 0, 0}, 0, 8, 0, 0};
}
enum class Mode {
    regular,
    landing,
    endpoints,
    staleCheck,
    mutation,
    missingMetadata,
    lateMetadataFailure,
    throwMetadata,
    invalidMetadata,
    missingCheck,
    badDetail,
    badRefusal,
    badCoverage,
    overspend,
    scratchFailure,
    scratch,
    throwing,
    ignoredTrajectory,
    reentrant,
    modelOverspend,
    modelNumeric,
    modelScratchFailure,
    modelPoseInvalid,
    modelPoseMutation
};
struct World {
    Mode mode{Mode::regular};
    uint64_t epoch{1}, token{}, validations{}, poses{}, loans{}, metadataReads{};
    RgnPreparedMovement* prepared{};
    bool modelContext{}, modelPose{}, worldQueryAllowed{};
    uint64_t modelToken{}, worldSamples{};
    RgnStatus poseStatus{rgnUnsupported};
};
RgnStatus read(void* user, RgnRevision* source, RgnVec3* gravity) {
    auto& world = *static_cast<World*>(user);
    ++world.metadataReads;
    if (world.mode == Mode::throwMetadata)
        throw std::runtime_error("metadata");
    if (world.mode == Mode::missingMetadata
        || (world.mode == Mode::lateMetadataFailure && world.metadataReads == 2))
        return rgnMissingData;
    *source = {7, world.epoch};
    *gravity = {};
    if (world.mode == Mode::invalidMetadata)
        gravity->x = std::numeric_limits<double>::quiet_NaN();
    return rgnReady;
}
RgnStatus validate(void* user,
                   uint64_t token,
                   const RgnHostMovementCandidate* input,
                   RgnMovementCheck* output) {
    auto& world = *static_cast<World*>(user);
    world.token = token;
    ++world.validations;
    require(input->body == 42 && input->source.identity == 7 && input->phase.duration == 1);
    *output = {{7, world.epoch}, rgnTrajectoryReady, rgnMovementRefusalNone, rgnMovementWhole, 1};
    RgnTrajectoryInfo info{};
    require(rgnTrajectoryInspect(token, &info) == rgnReady && info.body == 42
            && info.duration == 1);
    RgnHostMovementSample sample{};
    uint32_t detail{};
    require(rgnTrajectorySample(token, 1, &sample, &detail) == rgnReady
            && detail == rgnTrajectoryReady && std::abs(sample.state.position.x - 1) < 1e-7);
    switch (world.mode) {
        case Mode::landing:
            output->detail = rgnTrajectoryRefused;
            output->refusal = rgnMovementRefusalLanding;
            break;
        case Mode::endpoints:
            output->coverage = rgnMovementEndpoints;
            break;
        case Mode::staleCheck:
            ++output->source.revision;
            break;
        case Mode::mutation:
            ++world.epoch;
            break;
        case Mode::missingCheck:
            output->hasCheck = 0;
            break;
        case Mode::badDetail:
            output->detail = 999;
            break;
        case Mode::badRefusal:
            output->refusal = 999;
            break;
        case Mode::badCoverage:
            output->coverage = 999;
            break;
        case Mode::overspend: {
            uint64_t remaining{};
            require(rgnSearchRemaining(token, &remaining) == rgnReady);
            require(rgnSearchConsume(token, remaining + 1) == rgnWorkLimit);
            break;
        }
        case Mode::scratchFailure: {
            void* memory{};
            require(rgnSearchScratchAllocate(token, UINT64_MAX, 16, &memory) == rgnMemoryLimit);
            break;
        }
        case Mode::scratch: {
            void* memory{};
            require(rgnSearchScratchAllocate(token, 16, 16, &memory) == rgnReady && memory);
            break;
        }
        case Mode::throwing:
            throw std::runtime_error("body check");
        case Mode::ignoredTrajectory:
            require(rgnTrajectorySample(token, 2, &sample, &detail) == rgnInvalid);
            break;
        case Mode::reentrant: {
            RgnPreparedMovement* nested{};
            RgnMovementPreparationReport report{};
            require(rgnPrepareMovement(nullptr, nullptr, &nested, &report) == rgnReentrant);
            require(rgnPreparedMovementDestroy(world.prepared) == rgnReentrant);
            RgnStatus other{};
            std::thread thread([&] {
                uint64_t remaining{};
                other = rgnSearchRemaining(token, &remaining);
            });
            thread.join();
            require(other == rgnStale);
            break;
        }
        default:
            break;
    }
    return rgnReady;
}
RgnStatus pose(void* user,
               const RgnFollowingPoseRequest* request,
               double time,
               uint64_t* output,
               uint64_t available,
               uint64_t* work) {
    auto& world = *static_cast<World*>(user);
    ++world.poses;
    if (world.mode == Mode::modelPoseMutation)
        ++world.epoch;
    *work = 1;
    if (!available)
        return rgnWorkLimit;
    *output = time == 0                   ? request->initial.hostState
              : time == request->duration ? request->terminal.hostState
                                          : 77;
    return rgnReady;
}
RgnMovementModel* declaration(bool posed = false) {
    RgnMovementDescription description{};
    description.maximumSpeed = description.maximumRange = description.maximumDuration = 10;
    description.maximumAcceleration = 20;
    description.costPerSecond = 1;
    description.metric = rgnSpatial;
    description.contact = rgnEndpointSupport;
    description.endpoints = rgnSupportForbidden;
    description.poseFromWorld = posed;
    const double duration = 1;
    const RgnMovementCatalogueRow row{
        {"one", 3}, {{3, 1}, &description, nullptr}, {10, &duration, 1}};
    RgnMovementCatalogueInput input{};
    input.revision = {4, 1};
    input.entries = &row;
    input.entryCount = input.maximumEntries = input.maximumDurations = 1;
    input.maximumKeyBytes = 3;
    input.maximumBytes = input.conversionBytes = bytes;
    input.work = credits;
    RgnMovementCatalogue* catalogue{};
    RgnMovementCatalogueReport report{};
    require(rgnMovementCatalogueCreate(&input, &catalogue, &report) == rgnReady);
    RgnMovementModel* model{};
    RgnMovementModelReport captured{};
    require(rgnMovementCatalogueCaptureModel(catalogue, {"one", 3}, 3, bytes, &model, &captured)
            == rgnReady);
    require(rgnMovementCatalogueDestroy(catalogue) == rgnReady);
    return model;
}
RgnStatus predict(void*,
                  const RgnHostMovementRequest*,
                  const RgnVec3*,
                  uint64_t,
                  RgnHostMovementPrediction* output) {
    *output = {{}, {}, 3, 88, 2, rgnEndpointSupport};
    return rgnReady;
}
RgnStatus evaluate(void* user,
                   const RgnHostMovementCandidate* input,
                   double time,
                   uint64_t token,
                   RgnHostMovementSample* output) {
    auto& world = *static_cast<World*>(user);
    if (world.mode == Mode::modelOverspend) {
        uint64_t remaining{};
        require(rgnSearchRemaining(token, &remaining) == rgnReady);
        require(rgnSearchConsume(token, remaining + 1) == rgnWorkLimit);
    }
    *output = {state(input->phase.initial.position.x + time), {}, 1, 0};
    if (world.modelContext) {
        world.modelToken = token;
        uint64_t remaining{};
        require(rgnSearchRemaining(token, &remaining) == rgnReady && remaining > 2);
        require(rgnSearchConsume(token, 2) == rgnReady);
        void* scratch{};
        if (world.mode == Mode::modelScratchFailure)
            require(rgnSearchScratchAllocate(token, UINT64_MAX, 16, &scratch) == rgnMemoryLimit);
        else
            require(rgnSearchScratchAllocate(token, 16, 16, &scratch) == rgnReady && scratch);
        RgnRevision source{};
        RgnVec3 gravity{};
        const auto metadata = rgnMovementModelWorld(token, &source, &gravity);
        if (world.worldQueryAllowed)
            require(metadata == rgnReady && source.identity == 7 && source.revision == world.epoch
                    && gravity.x == 0);
        else
            require(metadata == rgnUnsupported);
        if (world.token) {
            uint64_t outer{};
            require(rgnSearchRemaining(world.token, &outer) == rgnStale);
        }
        if (world.modelPose) {
            uint64_t hostState{};
            uint32_t detail{};
            world.poseStatus = rgnMovementModelPose(
                token, world.mode == Mode::modelPoseInvalid ? 2 : time, &hostState, &detail);
            if (world.poseStatus == rgnReady) {
                require(detail == rgnTrajectoryReady);
                output->state.hostState = hostState;
            }
        }
    }
    if (world.mode == Mode::modelNumeric)
        output->acceleration.x = std::numeric_limits<double>::infinity();
    return rgnReady;
}
RgnStatus evaluateInWorld(void* user,
                          const RgnHostMovementCandidate* input,
                          double time,
                          uint64_t token,
                          RgnHostMovementSample* output) {
    ++static_cast<World*>(user)->worldSamples;
    return evaluate(user, input, time, token, output);
}
RgnStatus enclose(void*,
                  const RgnHostMovementCandidate* input,
                  double begin,
                  double end,
                  uint64_t,
                  RgnBounds* output) {
    *output = {{input->phase.initial.position.x + begin, 0, 0},
               {input->phase.initial.position.x + end, 0, 0}};
    return rgnReady;
}
RgnStatus loan(void* user) {
    ++static_cast<World*>(user)->loans;
    return rgnReady;
}
struct Fixture {
    World world;
    RgnMovementModel* model = declaration();
    RgnPreparedMovement* prepared{};
    RgnMovementPreparationReport report{};
    RgnMovementPreparationInput input{};
    Fixture() {
        input.model = model;
        input.request = {state(0), state(1), 42, 1};
        input.positionError = input.velocityError = 1e-7;
        input.work = credits;
        input.scratchBytes = input.maximumHandleBytes = bytes;
    }
    ~Fixture() {
        if (prepared)
            (void)rgnPreparedMovementDestroy(prepared);
        if (model)
            (void)rgnMovementModelDestroy(model);
    }
    RgnStatus prepare(bool posed = false) {
        const RgnSnapshotPoseHost sampler{pose, &world};
        const RgnMovementWorldHost host{&world, read, validate, posed ? &sampler : nullptr};
        return rgnPrepareMovement(&input, &host, &prepared, &report);
    }
    void hosted(bool scoped = false, bool withWorld = true) {
        world.modelContext = scoped;
        world.worldQueryAllowed = scoped && withWorld;
        require(rgnMovementModelDestroy(model) == rgnReady);
        RgnHostMovementDefinition definition{};
        definition.model = {5, 1};
        definition.predict = predict;
        definition.evaluate = evaluate;
        definition.evaluateInWorld = scoped && withWorld ? evaluateInWorld : nullptr;
        definition.enclose = enclose;
        definition.borrowCallbacks = loan;
        definition.user = &world;
        uint64_t retained{};
        require(rgnHostMovementModelCreate(&definition, bytes, &model, &retained) == rgnReady);
        input.model = model;
    }
    void trace() {
        require(rgnMovementModelDestroy(model) == rgnReady);
        const RgnSampledMove movement{{6, 1}, state(0), 0, 1, bytes, 2, 3, rgnEndpointSupport};
        const RgnSampledStep step{state(1), {{0, 0, 0}, {1, 0, 0}}};
        RgnMovementModelReport facts{};
        require(rgnSampledMovementModelCreate(
                    &movement, &step, 1, {7, 1}, 42, credits, bytes, bytes, &model, &facts)
                == rgnReady);
        input.model = model;
    }
};
void modelValues() {
    Fixture fixture;
    fixture.hosted(true);
    fixture.world.modelPose = true;
    require(fixture.prepare(true) == rgnReady && fixture.world.worldSamples > 0);
    RgnMovementSamplingReport sampled{};
    require(rgnPreparedMovementSample(fixture.prepared, .5, credits, bytes, &sampled) == rgnReady
            && sampled.sample.state.hostState == 77 && fixture.world.poseStatus == rgnReady);
    Fixture fallback;
    fallback.hosted(true, false);
    require(fallback.prepare() == rgnReady && fallback.world.worldSamples == 0);
    Fixture absent;
    absent.hosted(true);
    absent.world.modelPose = true;
    require(absent.prepare() == rgnReady && absent.world.poseStatus == rgnUnsupported);
}
void modelContracts() {
    for (const auto mode : {Mode::modelPoseInvalid, Mode::modelPoseMutation}) {
        Fixture fixture;
        fixture.hosted(true);
        fixture.world.modelPose = true;
        require(fixture.prepare(true) == rgnReady);
        fixture.world.mode = mode;
        RgnMovementSamplingReport sampled{};
        require(rgnPreparedMovementSample(fixture.prepared, .5, credits, bytes, &sampled)
                == (mode == Mode::modelPoseInvalid ? rgnInvalid : rgnStale));
        require(!sampled.hasSample);
    }
}
void modelResources() {
    Fixture measured;
    measured.hosted(true);
    require(measured.prepare() == rgnReady);
    const auto peak = measured.report.peakBytes;
    Fixture exact;
    exact.hosted(true);
    exact.input.scratchBytes = peak;
    require(exact.prepare() == rgnReady);
    Fixture shortScratch;
    shortScratch.hosted(true);
    shortScratch.input.scratchBytes = peak - 1;
    require(shortScratch.prepare() == rgnMemoryLimit && !shortScratch.prepared);
    Fixture ignored;
    ignored.hosted(true);
    ignored.world.mode = Mode::modelScratchFailure;
    require(ignored.prepare() == rgnMemoryLimit && !ignored.prepared);
}
void modelOwnership() {
    Fixture fixture;
    fixture.hosted(true);
    require(fixture.prepare() == rgnReady && fixture.world.modelToken);
    uint64_t remaining{};
    RgnRevision source{};
    RgnVec3 gravity{};
    require(rgnSearchRemaining(fixture.world.modelToken, &remaining) == rgnStale
            && rgnMovementModelWorld(fixture.world.modelToken, &source, &gravity) == rgnStale);
}
void values() {
    Fixture fixture;
    require(fixture.prepare() == rgnReady && fixture.prepared && fixture.report.hasCandidate);
    auto facts = fixture.report;
    require(facts.detail == rgnTrajectoryReady && facts.refusal == rgnMovementRefusalNone
            && facts.work > 0 && facts.handleBytes > 0 && facts.candidate.source.identity == 7
            && facts.candidate.phase.model.identity == 3 && facts.candidate.body == 42
            && facts.candidate.phase.duration == 1 && facts.bodyCheck.hasCheck
            && facts.bodyCheck.coverage == rgnMovementWhole);
    RgnMovementPreparationReport copied{};
    require(rgnPreparedMovementInspect(fixture.prepared, &copied) == rgnReady
            && copied.work == facts.work
            && copied.candidate.phase.cost == facts.candidate.phase.cost);
    RgnMovementSamplingReport sampled{};
    require(rgnPreparedMovementSample(fixture.prepared, 0.5, credits, bytes, &sampled) == rgnReady
            && sampled.hasSample && sampled.detail == rgnTrajectoryReady && sampled.work > 0
            && std::abs(sampled.sample.state.position.x - 0.5) < 1e-7 && !sampled.sample.hasContact
            && !sampled.sample.state.hasSupport);
    uint64_t remaining{};
    require(rgnSearchRemaining(fixture.world.token, &remaining) == rgnStale);
    require(rgnPreparedMovementBorrowCallbacks(fixture.prepared) == rgnAbsent);
}
void contracts() {
    const auto failed = [](Mode mode, RgnStatus expected, uint32_t detail) {
        Fixture fixture;
        fixture.world.mode = mode;
        require(fixture.prepare() == expected && !fixture.prepared && !fixture.report.hasCandidate
                && fixture.report.detail == detail);
        if (mode == Mode::missingMetadata || mode == Mode::throwMetadata
            || mode == Mode::invalidMetadata)
            require(!fixture.world.validations && !fixture.report.work);
        if (mode == Mode::lateMetadataFailure)
            require(!fixture.world.validations);
    };
    failed(Mode::endpoints, rgnUnsupported, rgnTrajectoryUnsupported);
    failed(Mode::staleCheck, rgnStale, rgnTrajectoryStale);
    failed(Mode::mutation, rgnStale, rgnTrajectoryStale);
    failed(Mode::missingMetadata, rgnMissingData, rgnTrajectoryMissingData);
    failed(Mode::lateMetadataFailure, rgnMissingData, rgnTrajectoryMissingData);
    failed(Mode::throwMetadata, rgnCallbackFailure, rgnTrajectoryCallbackFailure);
    failed(Mode::invalidMetadata, rgnInvalid, rgnTrajectoryInvalidInput);
    failed(Mode::missingCheck, rgnInvalid, rgnTrajectoryInvalidInput);
    failed(Mode::badDetail, rgnInvalid, rgnTrajectoryInvalidInput);
    failed(Mode::badRefusal, rgnInvalid, rgnTrajectoryInvalidInput);
    failed(Mode::badCoverage, rgnInvalid, rgnTrajectoryInvalidInput);
    failed(Mode::throwing, rgnCallbackFailure, rgnTrajectoryCallbackFailure);
    failed(Mode::ignoredTrajectory, rgnInvalid, rgnTrajectoryInvalidInput);
    Fixture landing;
    landing.world.mode = Mode::landing;
    require(landing.prepare() == rgnRefused && !landing.prepared
            && landing.report.refusal == rgnMovementRefusalLanding
            && landing.report.bodyCheck.refusal == rgnMovementRefusalLanding);
    Fixture stale;
    require(stale.prepare() == rgnReady);
    ++stale.world.epoch;
    RgnMovementSamplingReport sampled{};
    require(rgnPreparedMovementSample(stale.prepared, 0.5, credits, bytes, &sampled) == rgnStale
            && sampled.detail == rgnTrajectoryStale && !sampled.hasSample
            && !sampled.sample.state.position.x);
    Fixture invalid;
    invalid.input.request.initial.hasSupport = 2;
    require(invalid.prepare() == rgnInvalid && !invalid.prepared);
    for (bool supplied : {false, true}) {
        Fixture posed;
        require(rgnMovementModelDestroy(posed.model) == rgnReady);
        posed.model = declaration(true);
        posed.input.model = posed.model;
        posed.input.request.terminal.hostState = 11;
        require(posed.prepare(supplied) == (supplied ? rgnReady : rgnUnsupported));
        if (supplied) {
            require(rgnPreparedMovementSample(posed.prepared, 0.5, credits, bytes, &sampled)
                        == rgnReady
                    && sampled.sample.state.hostState == 77 && posed.world.poses > 0);
        }
    }
}
void resources() {
    Fixture baseline;
    baseline.world.mode = Mode::scratch;
    require(baseline.prepare() == rgnReady && baseline.report.peakBytes > 0);
    const auto facts = baseline.report;
    Fixture exact;
    exact.world.mode = Mode::scratch;
    exact.input.work = facts.work;
    exact.input.scratchBytes = facts.peakBytes;
    exact.input.maximumHandleBytes = facts.handleBytes;
    require(exact.prepare() == rgnReady && exact.report.work == facts.work);
    Fixture work;
    work.input.work = facts.work - 1;
    work.world.mode = Mode::scratch;
    require(work.prepare() == rgnWorkLimit && !work.prepared);
    Fixture memory;
    memory.input.scratchBytes = facts.peakBytes - 1;
    memory.world.mode = Mode::scratch;
    require(memory.prepare() == rgnMemoryLimit && !memory.prepared);
    Fixture fixed;
    fixed.input.maximumHandleBytes = facts.handleBytes - 1;
    require(fixed.prepare() == rgnMemoryLimit && !fixed.prepared && !fixed.report.work);
    for (auto mode : {Mode::overspend, Mode::scratchFailure}) {
        Fixture ignored;
        ignored.world.mode = mode;
        require(ignored.prepare() == (mode == Mode::overspend ? rgnWorkLimit : rgnMemoryLimit)
                && !ignored.prepared);
    }
    RgnMovementSamplingReport sampled{};
    require(rgnPreparedMovementSample(exact.prepared, 0.5, credits, 0, &sampled) == rgnReady
            && sampled.work > 0);
    const auto sampleWork = sampled.work;
    require(rgnPreparedMovementSample(exact.prepared, 0.5, sampleWork, 0, &sampled) == rgnReady
            && sampled.work == sampleWork);
    require(rgnPreparedMovementSample(exact.prepared, 0.5, sampleWork - 1, 0, &sampled)
                == rgnWorkLimit
            && !sampled.hasSample);
    require(rgnPreparedMovementSample(exact.prepared, 2, credits, bytes, &sampled) == rgnInvalid
            && !sampled.hasSample);
    Fixture host;
    host.hosted();
    require(host.prepare() == rgnReady);
    host.world.mode = Mode::modelOverspend;
    require(rgnPreparedMovementSample(host.prepared, 0.5, 5, bytes, &sampled) == rgnWorkLimit
            && !sampled.hasSample);
    host.world.mode = Mode::modelNumeric;
    require(rgnPreparedMovementSample(host.prepared, 0.5, credits, bytes, &sampled)
                == rgnNumericRange
            && !sampled.hasSample);
    host.world.mode = Mode::missingMetadata;
    require(rgnPreparedMovementSample(host.prepared, 0.5, credits, bytes, &sampled)
                == rgnMissingData
            && !sampled.hasSample);
    host.world.mode = Mode::regular;
    require(rgnPreparedMovementSample(host.prepared, 0.5, credits, bytes, &sampled) == rgnReady);
}
void ownership() {
    Fixture fixture;
    fixture.world.mode = Mode::reentrant;
    require(fixture.prepare() == rgnReady);
    require(rgnMovementModelDestroy(fixture.model) == rgnReady);
    fixture.model = nullptr;
    fixture.input = {};
    RgnMovementSamplingReport sample{};
    require(rgnPreparedMovementSample(fixture.prepared, 0.5, credits, bytes, &sample) == rgnReady);
    RgnStatus wrong{};
    std::thread thread([&] {
        RgnMovementPreparationReport facts{};
        wrong = rgnPreparedMovementInspect(fixture.prepared, &facts);
        require(!facts.hasCandidate
                && rgnPreparedMovementDestroy(fixture.prepared) == rgnWrongThread);
    });
    thread.join();
    require(wrong == rgnWrongThread);
    Fixture host;
    host.hosted();
    require(host.prepare() == rgnReady);
    require(rgnMovementModelDestroy(host.model) == rgnAuthorityUnresolved);
    require(rgnPreparedMovementBorrowCallbacks(host.prepared) == rgnReady && host.world.loans == 1);
    require(rgnPreparedMovementDestroy(host.prepared) == rgnReady);
    host.prepared = nullptr;
    require(rgnMovementModelDestroy(host.model) == rgnReady);
    host.model = nullptr;
    require(rgnPreparedMovementDestroy(nullptr) == rgnReady);
}
RgnStatus legacyValidate(
    void*, uint64_t, const RgnPhase*, const RgnBounds*, uint64_t, uint64_t, uint64_t* work) {
    *work = 0;
    return rgnReady;
}
void journey(Fixture& fixture) {
    require(fixture.prepare() == rgnReady);
    const auto& candidate = fixture.report.candidate;
    RgnMovementSequenceInput input{};
    input.world = candidate.source;
    input.request = {22, 1};
    input.initial = candidate.phase.initial;
    input.terminal = candidate.phase.terminal;
    input.body = candidate.body;
    input.positionError = input.velocityError = input.timeError = 1e-7;
    input.maximumStep = 1;
    input.work = credits;
    input.maximumPhases = 1;
    input.conversionBytes = input.checkBytes = input.sequenceScratchBytes = input.sequenceBytes =
        input.samplingBytes = input.maximumPlanBytes = bytes;
    const RgnMovementSequencePhase phase{
        fixture.model, {}, candidate.phase.duration, 0, rgnMovementGoal, 0};
    const RgnGroundHost world{nullptr, legacyValidate, nullptr};
    RgnPlan* plan{};
    RgnMovementSequenceReport facts{};
    // Preview facts select this ordinary sequence. Admission revalidates it;
    // a prepared candidate itself never grants command authority.
    require(rgnPrepareMovementSequence(&input, &phase, 1, &world, nullptr, &plan, &facts)
            == rgnReady);
    const RgnRevision execution{40, 1};
    RgnExecutionReport report{};
    require(rgnExecutionAdmit(plan, &execution, &report) == rgnReady);
    RgnObservation observed{};
    observed.body = input.body;
    observed.source = input.world;
    observed.state = input.initial;
    observed.version = 1;
    unsigned advances{};
    for (unsigned i = 0; i < 5 && report.phase != rgnExecCompleted; ++i) {
        RgnExecutionCommand command{};
        require(rgnExecutionPropose(plan, &observed, 1, &command, &report) == rgnReady
                && command.sequence);
        observed.owner = command.execution;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            RgnExecutionSamples samples{};
            require(rgnExecutionSample(plan, command.sequence, &observed.source, credits, &samples)
                    == rgnReady);
            const auto dt = command.end - command.begin;
            observed.state.position.x +=
                observed.state.velocity.x * dt + samples.begin.acceleration.x * dt * dt / 2;
            observed.state.velocity.x += samples.begin.acceleration.x * dt;
            observed.time += dt;
            ++advances;
            if (command.phaseFinal && command.releasesAtPhaseEnd) {
                observed.owner = {};
                observed.hasOwner = 0;
            }
        } else
            require(command.kind == rgnCommandBegin);
        ++observed.version;
        RgnExecutionReceipt receipt{};
        receipt.execution = command.execution;
        receipt.sequence = command.sequence;
        receipt.observation = observed;
        receipt.disposition = rgnReceiptApplied;
        receipt.hasObservation = 1;
        require(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady);
    }
    require(report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree
            && !observed.hasOwner && advances == 1
            && std::abs(observed.state.position.x - 1) < 1e-7);
    require(rgnPlanDestroy(plan) == rgnReady);
}
void consumers() {
    Fixture declared;
    journey(declared);
    Fixture trace;
    trace.trace();
    journey(trace);
    RgnMovementSamplingReport sampled{};
    require(rgnPreparedMovementSample(trace.prepared, 0.5, credits, bytes, &sampled)
                == rgnUnsupported
            && !sampled.hasSample);
    require(rgnPreparedMovementSample(trace.prepared, 1, credits, bytes, &sampled) == rgnReady
            && sampled.hasSample && sampled.sample.hasContact && !sampled.sample.state.hasSupport
            && sampled.sample.state.position.x == 1);
    Fixture host;
    host.hosted(true);
    journey(host);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2 && rgnAbiVersion() == rgnAbiCurrent);
        const std::string_view category(argv[1]);
        if (category == "values") {
            values();
            modelValues();
        } else if (category == "contracts") {
            contracts();
            modelContracts();
        } else if (category == "resources") {
            resources();
            modelResources();
        } else if (category == "ownership") {
            ownership();
            modelOwnership();
        } else if (category == "consumers")
            consumers();
        else
            require(false);
        std::printf("PASS prepared movement %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
