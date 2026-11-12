// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <source_location>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
void require(bool value, std::source_location at = std::source_location::current()) {
    if (!value)
        throw std::runtime_error("engagement contract line " + std::to_string(at.line()));
}
thread_local RgnMovementEngagement* recursiveOwner{};
thread_local unsigned recursiveCalls{};
RgnStatus
validate(void*, uint64_t, const RgnPhase*, const RgnBounds*, uint64_t, uint64_t, uint64_t* work) {
    *work = 0;
    if (recursiveOwner) {
        RgnEngagementInfo output{};
        require(rgnEngagementInspect(recursiveOwner, &output) == rgnReentrant);
        require(rgnEngagementDestroy(recursiveOwner) == rgnReentrant);
        require(rgnEngagementBorrowCallbacks(recursiveOwner) == rgnReentrant);
        ++recursiveCalls;
    }
    return rgnReady;
}
struct Fixture {
    RgnPlan* plan{};
    RgnExecutionReport report{};
    RgnObservation observed{};
    Fixture() {
        RgnGroundInput input{};
        input.world = {7, 1};
        input.request = {22, 1};
        input.body = 42;
        input.initial = {{0, 0, 0}, {1, 0, 0}, 0, 9, 0, 0};
        input.terminal = {{1, 0, 0}, {1, 0, 0}, 0, 9, 0, 0};
        input.positionError = input.velocityError = input.timeError = 1e-6;
        input.maximumStep = .25;
        input.work = 1000000;
        input.inputBytes = input.sequenceBytes = input.sequenceScratchBytes = 65536;
        input.checkBytes = input.samplingBytes = 8192;
        input.sequencePhases = 2;
        input.movementChoices = 1;
        RgnMove model{};
        model.model = {4, 1};
        model.speed = 12;
        model.acceleration = 32;
        model.range = model.generationDistance = 8;
        model.maximumDuration = 2;
        model.duration = model.costPerSecond = 1;
        model.metric = rgnSpatial;
        model.contact = rgnEndpointSupport;
        model.endpoints = rgnSupportForbidden;
        const RgnDeclaredPhase phase{input.terminal, 1, 0};
        const RgnGroundHost host{nullptr, validate, nullptr};
        RgnPlanReport prepared{};
        require(rgnPrepareGroundSequence(&input, &model, 1, &phase, 1, &host, &plan, &prepared)
                    == rgnReady
                && plan);
        observed.source = input.world;
        observed.body = input.body;
        observed.version = 1;
        observed.state = input.initial;
    }
    ~Fixture() {
        if (plan)
            (void)rgnPlanDestroy(plan);
    }
    void admit() {
        const RgnRevision identity{40, 1};
        require(rgnExecutionAdmit(plan, &identity, &report) == rgnReady);
    }
    RgnExecutionCommand propose() {
        RgnExecutionCommand command{};
        require(rgnExecutionPropose(plan, &observed, .25, &command, &report) == rgnReady
                && command.sequence);
        return command;
    }
    void apply(const RgnExecutionCommand& command) {
        observed.owner = command.execution;
        observed.hasOwner = 1;
        if (command.kind == rgnCommandAdvance) {
            RgnExecutionSamples samples{};
            require(rgnExecutionSample(plan, command.sequence, &observed.source, 1000, &samples)
                    == rgnReady);
            observed.state.position = samples.end.position;
            observed.state.velocity = samples.end.velocity;
            observed.state.hostState = samples.end.hostState;
            observed.time += command.end - command.begin;
            if (command.phaseFinal && command.releasesAtPhaseEnd) {
                observed.hasOwner = 0;
                observed.owner = {};
            }
        } else if (command.kind == rgnCommandInterrupt) {
            observed.state.velocity = {};
            observed.owner = {};
            observed.hasOwner = 0;
        } else
            require(command.kind == rgnCommandBegin);
        ++observed.version;
        RgnExecutionReceipt receipt{};
        receipt.observation = observed;
        receipt.execution = command.execution;
        receipt.sequence = command.sequence;
        receipt.disposition = rgnReceiptApplied;
        receipt.hasObservation = 1;
        require(rgnExecutionAcknowledge(plan, &receipt, &report) == rgnReady);
    }
    void active() {
        admit();
        const auto command = propose();
        require(command.kind == rgnCommandBegin);
        apply(command);
    }
    void finish() {
        for (unsigned i = 0; i < 8 && report.phase == rgnExecActive; ++i)
            apply(propose());
        require(report.phase == rgnExecCompleted && report.authority == rgnAuthorityFree);
    }
    void close() {
        require(rgnPlanDestroy(plan) == rgnReady);
        plan = nullptr;
    }
};
struct Capture {
    RgnMovementEngagement* handle{};
    RgnEngagementInfo metadata{};
    explicit Capture(RgnPlan* plan, uint64_t maximumBytes = 65536) {
        require(rgnExecutionEngagementCapture(plan, maximumBytes, &handle, &metadata) == rgnReady
                && handle);
    }
    Capture(const Capture&) = delete;
    Capture& operator=(const Capture&) = delete;
    ~Capture() {
        if (handle)
            (void)rgnEngagementDestroy(handle);
    }
};
void absent(RgnPlan* plan) {
    RgnMovementEngagement* result{};
    RgnEngagementInfo info{};
    info.remaining = 99;
    require(rgnExecutionEngagementCapture(plan, 0, &result, &info) == rgnAbsent && !result
            && !info.retainedBytes && info.remaining == 0);
}
RgnEngagementBoundsReport bounds(Capture& capture, double begin, double end, uint64_t work = 1000) {
    RgnEngagementBoundsReport result{};
    require(rgnEngagementBounds(capture.handle, begin, end, work, 0, &result) == rgnReady
            && result.hasBounds && result.detail == rgnTrajectoryReady && result.peakBytes == 0);
    return result;
}
void values() {
    Fixture fixture;
    fixture.active();
    Capture capture(fixture.plan);
    require(rgnEngagementBorrowCallbacks(capture.handle) == rgnAbsent);
    const auto& info = capture.metadata;
    require(info.observation.body == 42 && info.observation.source.identity == 7
            && info.observation.owner.identity == 40 && info.observation.hasOwner
            && info.observation.version == 2 && info.receiptSequence == 1 && info.remaining == 1
            && info.retainedBytes > 0);
    const auto first = bounds(capture, 0, .25), second = bounds(capture, .5, .75);
    // The native interval enclosure can be wider than the linear image.
    // Cover the known linear trajectory, then use a point query to distinguish
    // time mapping without imposing an unpromised tight interval enclosure.
    for (double time : {0., .125, .25})
        require(first.bounds.minimum.x <= time && first.bounds.maximum.x >= time);
    for (double time : {.5, .625, .75})
        require(second.bounds.minimum.x <= time && second.bounds.maximum.x >= time);
    const auto point = bounds(capture, .5, .5);
    require(point.bounds.minimum.x <= .5 && point.bounds.maximum.x >= .5
            && point.bounds.minimum.x > .4999999 && point.bounds.maximum.x < .5000001);
    RgnEngagementInfo again{};
    require(rgnEngagementInspect(capture.handle, &again) == rgnReady
            && again.receiptSequence == info.receiptSequence && again.remaining == info.remaining);
    fixture.finish();
    fixture.close();
}
void contracts() {
    Fixture fixture;
    absent(fixture.plan);
    fixture.admit();
    absent(fixture.plan);
    const auto command = fixture.propose();
    absent(fixture.plan);
    fixture.apply(command);
    Capture capture(fixture.plan);
    require(rgnEngagementInspect(nullptr, &capture.metadata) == rgnInvalid);
    require(rgnEngagementInspect(capture.handle, nullptr) == rgnInvalid);
    for (const auto end : {-1., 2., std::numeric_limits<double>::infinity()}) {
        RgnEngagementBoundsReport result{};
        result.hasBounds = 1;
        require(rgnEngagementBounds(capture.handle, 0, end, 1000, 0, &result) == rgnInvalid
                && result.detail == rgnTrajectoryInvalidInput && !result.hasBounds);
    }
    require(rgnExecutionInterrupt(fixture.plan, &fixture.report) == rgnReady);
    absent(fixture.plan);
    fixture.apply(fixture.propose());
    require(fixture.report.phase == rgnExecInterrupted
            && fixture.report.authority == rgnAuthorityFree);
    fixture.close();
    require(bounds(capture, 0, .5).hasBounds);
    require(rgnEngagementDestroy(nullptr) == rgnReady);
}
void resources() {
    Fixture fixture;
    fixture.active();
    Capture initial(fixture.plan);
    Capture exact(fixture.plan, initial.metadata.retainedBytes);
    RgnMovementEngagement* denied{};
    RgnEngagementInfo report{};
    require(rgnExecutionEngagementCapture(
                fixture.plan, initial.metadata.retainedBytes - 1, &denied, &report)
                == rgnMemoryLimit
            && !denied && !report.retainedBytes);
    const auto used = bounds(initial, 0, .5).work;
    require(used > 0 && bounds(initial, 0, .5, used).work == used);
    RgnEngagementBoundsReport failure{};
    require(rgnEngagementBounds(initial.handle, 0, .5, used - 1, 0, &failure) == rgnWorkLimit
            && !failure.hasBounds && failure.detail == rgnTrajectoryWorkLimit
            && failure.work <= used - 1);
    fixture.finish();
    fixture.close();
}
void ownership() {
    Fixture fixture;
    fixture.active();
    Capture capture(fixture.plan);
    bool wrongThreadRefused{};
    std::thread wrong([&] {
        RgnEngagementInfo report{};
        RgnEngagementBoundsReport query{};
        RgnMovementEngagement* output{};
        wrongThreadRefused =
            rgnEngagementInspect(capture.handle, &report) == rgnWrongThread
            && rgnEngagementBounds(capture.handle, 0, .5, 1000, 0, &query) == rgnWrongThread
            && rgnEngagementDestroy(capture.handle) == rgnWrongThread
            && rgnExecutionEngagementCapture(fixture.plan, 65536, &output, &report)
                   == rgnWrongThread
            && !output;
    });
    wrong.join();
    require(wrongThreadRefused);
    recursiveOwner = capture.handle;
    {
        Fixture callback;
        callback.close();
    }
    recursiveOwner = nullptr;
    require(recursiveCalls > 0 && bounds(capture, 0, .5).hasBounds);
    fixture.finish();
    fixture.close();
}
void consumers() {
    Fixture fixture;
    fixture.active();
    Capture first(fixture.plan);
    fixture.apply(fixture.propose());
    Capture second(fixture.plan);
    require(second.metadata.remaining == .75 && second.metadata.receiptSequence == 2
            && second.metadata.observation.version > first.metadata.observation.version);
    const auto oldBounds = bounds(first, 0, 0), newBounds = bounds(second, 0, 0);
    require(oldBounds.bounds.minimum.x <= 0 && oldBounds.bounds.maximum.x >= 0
            && oldBounds.bounds.maximum.x < .0000001 && newBounds.bounds.minimum.x > .2499999
            && newBounds.bounds.minimum.x <= .25 && newBounds.bounds.maximum.x >= .25
            && newBounds.bounds.maximum.x < .2500001);
    fixture.finish();
    absent(fixture.plan);
    fixture.close();
    require(bounds(first, 0, first.metadata.remaining).hasBounds
            && bounds(second, 0, second.metadata.remaining).hasBounds);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2 && rgnAbiVersion() == rgnAbiCurrent);
        const std::string_view category{argv[1]};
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
        std::cout << "PASS engagement " << category << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
