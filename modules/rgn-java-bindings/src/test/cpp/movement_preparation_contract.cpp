// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <array>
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
        throw std::runtime_error("movement preparation line " + std::to_string(at.line()));
}
RgnState state(double x) {
    return {{x, 0, 0}, {1, 0, 0}, 0, 8, 0, 0};
}
enum class Mode {
    regular,
    refusal,
    missing,
    invalid,
    overspend,
    scratchFailure,
    scratch,
    mutation,
    throwing,
    metadataFailure,
    reentrant,
    lateRefusal,
    collision,
    badDetail,
    badRefusal,
    pose
};
struct Host {
    Mode mode{Mode::regular};
    uint64_t revision{1}, token{}, calls{}, validations{}, poses{};
};
RgnRevision revision(void* user) {
    auto& host = *static_cast<Host*>(user);
    if (host.mode == Mode::metadataFailure)
        throw std::runtime_error("metadata failure");
    return {30, host.revision};
}
RgnStatus endpoint(void* user,
                   uint64_t token,
                   uint64_t query,
                   const RgnMovementEndpointContext* input,
                   RgnMovementEndpointResult* output) {
    auto& host = *static_cast<Host*>(user);
    host.token = token;
    ++host.calls;
    require(query == 99 && input->body == 42 && input->duration == 1 && input->start.position.x == 0
            && input->goal.position.x == 2 && input->initial.position.x == double(input->phase)
            && input->elapsed == double(input->phase));
    *output = {state(1), rgnTrajectoryReady, rgnMovementRefusalNone, 1, 0};
    switch (host.mode) {
        case Mode::refusal:
            output->detail = rgnTrajectoryRefused;
            output->refusal = rgnMovementRefusalEndpoint;
            output->hasState = 0;
            break;
        case Mode::lateRefusal:
            if (input->phase == 1) {
                output->detail = rgnTrajectoryRefused;
                output->refusal = rgnMovementRefusalCapability;
                output->hasState = 0;
            }
            break;
        case Mode::missing:
            return rgnMissingData;
        case Mode::pose:
            output->state.hostState = 11;
            break;
        case Mode::invalid:
            output->hasState = 2;
            break;
        case Mode::badDetail:
            output->detail = 999;
            break;
        case Mode::badRefusal:
            output->refusal = 999;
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
        case Mode::mutation:
            ++host.revision;
            break;
        case Mode::throwing:
            throw std::runtime_error("endpoint failure");
        case Mode::reentrant: {
            RgnPlan* plan{};
            RgnMovementSequenceReport report{};
            require(
                rgnPrepareMovementSequence(nullptr, nullptr, 0, nullptr, nullptr, &plan, &report)
                == rgnReentrant);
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
RgnStatus validate(void* user,
                   uint64_t body,
                   const RgnPhase* phase,
                   const RgnBounds* bounds,
                   uint64_t token,
                   uint64_t,
                   uint64_t* work) {
    auto& host = *static_cast<Host*>(user);
    *work = 0;
    require(body == 42 && bounds->minimum.x <= phase->initial.position.x
            && bounds->maximum.x >= phase->terminal.position.x);
    RgnHostMovementSample sample{};
    uint32_t detail{};
    require(rgnTrajectorySample(token, phase->duration, &sample, &detail) == rgnReady
            && detail == rgnTrajectoryReady
            && std::abs(sample.state.position.x - phase->terminal.position.x) < 1e-7);
    ++host.validations;
    return host.mode == Mode::collision ? rgnCollision : rgnReady;
}
RgnMovementModel* declaration(bool pose = false) {
    RgnMovementDescription description{};
    description.maximumSpeed = description.maximumRange = description.maximumDuration = 10;
    description.maximumAcceleration = 20;
    description.costPerSecond = 1;
    description.metric = rgnSpatial;
    description.contact = rgnEndpointSupport;
    description.endpoints = rgnSupportForbidden;
    description.poseFromWorld = pose ? 1 : 0;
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
                  RgnHostMovementPrediction* output,
                  uint64_t* work) {
    *work = 0;
    *output = {{}, {}, 3, 88, 0, rgnEndpointSupport};
    return rgnReady;
}
RgnStatus sample(void*,
                 const RgnHostMovementCandidate* input,
                 double time,
                 uint64_t,
                 RgnHostMovementSample* output,
                 uint64_t* work) {
    *work = 0;
    *output = {state(input->phase.initial.position.x + time), {}, 1, 0};
    return rgnReady;
}
RgnStatus enclose(void*,
                  const RgnHostMovementCandidate* input,
                  double begin,
                  double end,
                  uint64_t,
                  RgnBounds* output,
                  uint64_t* work) {
    *work = 0;
    *output = {{input->phase.initial.position.x + begin, 0, 0},
               {input->phase.initial.position.x + end, 0, 0}};
    return rgnReady;
}
RgnStatus poseSample(void* user,
                     const RgnFollowingPoseRequest* request,
                     double elapsed,
                     uint64_t* state,
                     uint64_t available,
                     uint64_t* work) {
    auto& host = *static_cast<Host*>(user);
    ++host.poses;
    *work = 0;
    if (!available)
        return rgnWorkLimit;
    *work = 1;
    *state = elapsed == 0                   ? request->initial.hostState
             : elapsed == request->duration ? request->terminal.hostState
                                            : request->initial.hostState + 100;
    return rgnReady;
}
struct Fixture {
    Host host;
    RgnMovementModel* model = declaration();
    RgnMovementModel* extra{};
    RgnMovementSequenceInput input{};
    std::array<RgnMovementSequencePhase, 2> phases{};
    RgnPlan* plan{};
    bool samplesPose{};
    RgnMovementSequenceReport report{};
    Fixture() {
        input.world = {7, 1};
        input.request = {22, 1};
        input.initial = state(0);
        input.terminal = state(2);
        input.body = 42;
        input.positionError = input.velocityError = input.timeError = 1e-7;
        input.maximumStep = 1;
        input.work = credits;
        input.conversionBytes = input.checkBytes = input.sequenceScratchBytes =
            input.sequenceBytes = input.samplingBytes = input.maximumPlanBytes = bytes;
        input.maximumPhases = 2;
        phases[0] = {model, {}, 1, 99, rgnMovementQuery, 0};
        phases[1] = {model, {}, 1, 0, rgnMovementGoal, 0};
    }
    ~Fixture() {
        if (plan)
            (void)rgnPlanDestroy(plan);
        if (extra)
            (void)rgnMovementModelDestroy(extra);
        if (model)
            (void)rgnMovementModelDestroy(model);
    }
    RgnStatus prepare(bool queries = true) {
        const RgnGroundHost world{nullptr, validate, &host};
        const RgnMovementEndpointHost endpoints{&host, revision, endpoint};
        const RgnSnapshotPoseHost pose{poseSample, &host};
        auto values = input;
        values.pose = samplesPose ? &pose : nullptr;
        return rgnPrepareMovementSequence(&values,
                                          phases.data(),
                                          phases.size(),
                                          &world,
                                          queries ? &endpoints : nullptr,
                                          &plan,
                                          &report);
    }
    void close() {
        require(rgnPlanDestroy(plan) == rgnReady);
        plan = nullptr;
    }
    void trace() {
        const RgnSampledMove move{{6, 1}, state(0), 0, 1, bytes, 2, 0, rgnEndpointSupport};
        const RgnSampledStep step{state(1), {{0, 0, 0}, {1, 0, 0}}};
        RgnMovementModelReport output{};
        require(
            rgnSampledMovementModelCreate(
                &move, &step, 1, input.world, input.body, credits, bytes, bytes, &extra, &output)
            == rgnReady);
        phases[0].model = extra;
    }
    void hosted() {
        RgnHostMovementDefinition definition{};
        definition.model = {5, 1};
        definition.predict = predict;
        definition.evaluate = sample;
        definition.enclose = enclose;
        uint64_t retained{};
        require(rgnHostMovementModelCreate(&definition, bytes, &extra, &retained) == rgnReady);
        phases[1].model = extra;
    }
    RgnExecutionReport admit() {
        const RgnRevision execution{40, 1};
        RgnExecutionReport output{};
        require(rgnExecutionAdmit(plan, &execution, &output) == rgnReady);
        return output;
    }
};
void posed(bool supplied) {
    Fixture fixture;
    require(rgnMovementModelDestroy(fixture.model) == rgnReady);
    fixture.model = declaration(true);
    fixture.phases[0].model = fixture.phases[1].model = fixture.model;
    fixture.host.mode = Mode::pose;
    fixture.samplesPose = supplied;
    fixture.input.initial.hostState = 10;
    fixture.input.terminal.hostState = 12;
    const auto status = fixture.prepare();
    require(status == (supplied ? rgnReady : rgnUnsupported));
    require(supplied ? fixture.plan && fixture.host.poses > 0 : !fixture.plan);
}
void values() {
    posed(false);
    posed(true);
    Fixture fixture;
    require(fixture.prepare() == rgnReady && fixture.plan && fixture.host.calls == 1);
    const auto report = fixture.report;
    require(report.hasSequence && report.hasQueries && report.request.identity == 22
            && report.source.identity == 7 && report.queries.identity == 30
            && report.queries.revision == 1 && report.preparedPhases == 2 && report.duration == 2
            && report.cost == 2 && report.totalWork == report.work + 2 && report.conversionPeakBytes
            && report.peakScratchBytes && report.peakRetainedBytes && report.residentBytes
            && report.controlBytes && report.planBytes);
    uint64_t unused{};
    require(rgnSearchRemaining(fixture.host.token, &unused) == rgnStale);
    require(fixture.admit().phase == rgnExecReady);
    RgnMovementSequenceReport copied{};
    require(rgnPlanMovementPreparation(fixture.plan, &copied) == rgnReady
            && copied.totalWork == report.totalWork && copied.hasQueries
            && copied.cost == report.cost);
    fixture.close();
    require(copied.cost == 2 && copied.preparedPhases == 2);
}
void contracts() {
    Fixture missing;
    require(missing.prepare(false) == rgnUnsupported && !missing.plan
            && missing.report.detail == rgnTrajectoryUnsupported
            && missing.report.refusal == rgnMovementRefusalCapability);
    Fixture invalid;
    invalid.host.mode = Mode::invalid;
    require(invalid.prepare() == rgnInvalid && !invalid.plan
            && invalid.report.detail == rgnTrajectoryInvalidInput);
    Fixture malformedStatus;
    malformedStatus.host.mode = Mode::badDetail;
    require(malformedStatus.prepare() == rgnInvalid && !malformedStatus.plan);
    Fixture malformedRefusal;
    malformedRefusal.host.mode = Mode::badRefusal;
    require(malformedRefusal.prepare() == rgnInvalid && !malformedRefusal.plan);
    Fixture collision;
    collision.host.mode = Mode::collision;
    require(collision.prepare() == rgnCollision && !collision.plan
            && collision.report.detail == rgnTrajectoryRefused
            && collision.report.refusal == rgnMovementRefusalCollision);
    Fixture refused;
    refused.host.mode = Mode::refusal;
    require(refused.prepare() == rgnRefused && !refused.plan
            && refused.report.refusal == rgnMovementRefusalEndpoint);
    Fixture late;
    late.host.mode = Mode::lateRefusal;
    late.phases[1].target = rgnMovementQuery;
    late.phases[1].query = 99;
    require(late.prepare() == rgnRefused && !late.plan && late.report.preparedPhases == 1
            && late.report.peakRetainedBytes && !late.report.residentBytes
            && !late.report.hasSequence && !late.report.duration && !late.report.cost
            && !late.report.source.identity && !late.report.hasQueries);
    Fixture metadata;
    metadata.host.mode = Mode::metadataFailure;
    require(metadata.prepare() == rgnCallbackFailure && !metadata.plan);
    Fixture changed;
    changed.host.mode = Mode::mutation;
    require(changed.prepare() == rgnStale && !changed.plan
            && changed.report.detail == rgnTrajectoryStale);
    Fixture dispatch;
    dispatch.host.mode = Mode::missing;
    require(dispatch.prepare() == rgnMissingData && !dispatch.plan
            && dispatch.report.detail == rgnTrajectoryMissingData);
    Fixture thrown;
    thrown.host.mode = Mode::throwing;
    require(thrown.prepare() == rgnCallbackFailure && !thrown.plan);
}
void resources() {
    Fixture baseline;
    require(baseline.prepare() == rgnReady);
    const auto report = baseline.report;
    Fixture exact;
    exact.input.work = report.totalWork;
    exact.input.conversionBytes = report.conversionPeakBytes;
    exact.input.sequenceScratchBytes = report.peakScratchBytes;
    exact.input.sequenceBytes = report.peakRetainedBytes;
    exact.input.maximumPlanBytes = report.planBytes;
    require(exact.prepare() == rgnReady && exact.report.totalWork == report.totalWork);
    Fixture work;
    work.input.work = report.totalWork - 1;
    require(work.prepare() == rgnWorkLimit && !work.plan);
    Fixture conversion;
    conversion.input.conversionBytes = report.conversionPeakBytes - 1;
    require(conversion.prepare() == rgnMemoryLimit && !conversion.plan && !conversion.host.calls);
    Fixture retained;
    retained.input.sequenceBytes = report.peakRetainedBytes - 1;
    require(retained.prepare() == rgnMemoryLimit && !retained.plan);
    Fixture fixed;
    fixed.input.maximumPlanBytes = report.planBytes - 1;
    require(fixed.prepare() == rgnMemoryLimit && !fixed.plan && !fixed.report.totalWork);
    Fixture count;
    count.input.maximumPhases = 1;
    require(count.prepare() == rgnMemoryLimit && !count.plan
            && count.report.detail == rgnTrajectoryPhaseLimit);
    Fixture overspend;
    overspend.host.mode = Mode::overspend;
    require(overspend.prepare() == rgnWorkLimit && !overspend.plan);
    Fixture scratch;
    scratch.host.mode = Mode::scratchFailure;
    require(scratch.prepare() == rgnMemoryLimit && !scratch.plan);
    Fixture allocated;
    allocated.host.mode = Mode::scratch;
    require(allocated.prepare() == rgnReady);
}
void ownership() {
    Fixture fixture;
    fixture.host.mode = Mode::reentrant;
    require(fixture.prepare() == rgnReady);
    require(rgnMovementModelDestroy(fixture.model) == rgnReady);
    fixture.model = nullptr;
    fixture.phases = {};
    RgnStatus wrong{};
    std::thread thread([&] {
        RgnMovementSequenceReport report{};
        report.totalWork = 9;
        wrong = rgnPlanMovementPreparation(fixture.plan, &report);
        require(!report.totalWork);
    });
    thread.join();
    require(wrong == rgnWrongThread && fixture.admit().phase == rgnExecReady);
    fixture.close();
    Fixture stale;
    require(stale.prepare() == rgnReady);
    ++stale.host.revision;
    auto failed = stale.admit();
    require(failed.phase == rgnExecReady);
    RgnObservation observed{};
    observed.body = stale.input.body;
    observed.source = stale.input.world;
    observed.state = stale.input.initial;
    observed.version = 1;
    RgnExecutionCommand command{};
    require(rgnExecutionPropose(stale.plan, &observed, 1, &command, &failed) == rgnReady
            && !command.sequence);
    require(failed.phase == rgnExecFailed && failed.authority == rgnAuthorityFree
            && failed.movement == rgnStale);
}
void journey(Fixture& fixture) {
    require(fixture.prepare() == rgnReady);
    if (fixture.extra && fixture.phases[1].model == fixture.extra)
        require(rgnMovementModelDestroy(fixture.extra) == rgnAuthorityUnresolved);
    auto report = fixture.admit();
    RgnObservation observed{};
    observed.body = fixture.input.body;
    observed.source = fixture.input.world;
    observed.state = fixture.input.initial;
    observed.version = 1;
    unsigned advances{};
    for (unsigned i = 0; i < 8 && report.phase != rgnExecCompleted; ++i) {
        RgnExecutionCommand command{};
        require(rgnExecutionPropose(fixture.plan, &observed, 1, &command, &report) == rgnReady
                && command.sequence);
        observed.owner = command.execution;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            RgnExecutionSamples samples{};
            require(rgnExecutionSample(
                        fixture.plan, command.sequence, &observed.source, credits, &samples)
                    == rgnReady);
            const auto dt = command.end - command.begin;
            // Uniform fixture dynamics integrated from velocity/acceleration;
            // never assign the predicted terminal position as an applied effect.
            observed.state.position.x +=
                observed.state.velocity.x * dt + samples.begin.acceleration.x * dt * dt / 2;
            observed.state.velocity.x += samples.begin.acceleration.x * dt;
            observed.time += dt;
            ++advances;
            require(std::abs(observed.state.position.x - samples.end.position.x) < 1e-7);
            if (command.phaseFinal && command.releasesAtPhaseEnd) {
                observed.owner = {};
                observed.hasOwner = 0;
            }
        } else {
            require(command.kind == rgnCommandBegin || command.kind == rgnCommandTransition);
        }
        ++observed.version;
        RgnExecutionReceipt receipt{};
        receipt.execution = command.execution;
        receipt.sequence = command.sequence;
        receipt.observation = observed;
        receipt.disposition = rgnReceiptApplied;
        receipt.hasObservation = 1;
        require(rgnExecutionAcknowledge(fixture.plan, &receipt, &report) == rgnReady);
    }
    require(report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree
            && !observed.hasOwner && advances == 2
            && std::abs(observed.state.position.x - 2) < 1e-7);
    fixture.close();
    if (fixture.extra && fixture.phases[1].model == fixture.extra) {
        require(rgnMovementModelDestroy(fixture.extra) == rgnReady);
        fixture.extra = nullptr;
    }
}
void consumers() {
    Fixture declared;
    journey(declared);
    Fixture trace;
    trace.trace();
    journey(trace);
    Fixture host;
    host.hosted();
    journey(host);
    Fixture explicitTarget;
    explicitTarget.phases[0].target = rgnMovementEndpoint;
    explicitTarget.phases[0].endpoint = state(1);
    explicitTarget.phases[0].query = 0;
    journey(explicitTarget);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2 && rgnAbiVersion() == rgnAbiCurrent);
        const std::string_view category(argv[1]);
        if (category == "values")
            values();
        else if (category == "contracts")
            contracts();
        else if (category == "resources")
            resources();
        else if (category == "ownership")
            ownership();
        else if (category == "consumers")
            consumers();
        else
            require(false);
        std::printf("PASS movement preparation %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
