// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation.h"
#include <cmath>
#include <iostream>
#include <source_location>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
void require(bool value, std::source_location location = std::source_location::current()) {
    if (!value)
        throw std::runtime_error("trajectory contract line " + std::to_string(location.line()));
}
struct Host {
    std::string_view category;
    uint64_t token{}, calls{};
};
RgnGroundInput input() {
    RgnGroundInput v{};
    v.world = {7, 1};
    v.request = {22, 1};
    v.body = 42;
    v.initial = {{0, 0, 0}, {1, 4, 0}, 0, 9, 0, 0};
    v.terminal = {{1, 0, 0}, {1, -4, 0}, 0, 9, 0, 0};
    v.positionError = v.velocityError = v.timeError = 1e-6;
    v.maximumStep = .25;
    v.work = 1000000;
    v.inputBytes = 65536;
    v.checkBytes = 8192;
    v.samplingBytes = 8192;
    v.sequencePhases = 2;
    v.sequenceScratchBytes = 65536;
    v.sequenceBytes = 65536;
    v.movementChoices = 1;
    return v;
}
RgnMove model() {
    RgnMove m{};
    m.model = {4, 1};
    m.speed = 12;
    m.acceleration = 32;
    m.range = m.generationDistance = 8;
    m.maximumDuration = 2;
    m.duration = 1;
    m.costPerSecond = 1;
    m.metric = rgnSpatial;
    m.contact = rgnEndpointSupport;
    m.endpoints = rgnSupportForbidden;
    return m;
}
RgnStatus validate(void* user,
                   uint64_t body,
                   const RgnPhase* phase,
                   const RgnBounds* envelope,
                   uint64_t token,
                   uint64_t available,
                   uint64_t* work) {
    auto& host = *static_cast<Host*>(user);
    host.token = token;
    ++host.calls;
    require(body == 42 && phase->duration == 1 && available > 0 && token);
    *work = 0;
    RgnTrajectoryInfo info{};
    require(rgnTrajectoryInspect(token, &info) == rgnReady && info.source.identity == 7
            && info.model.identity == 4 && info.body == 42 && info.duration == 1);
    RgnHostMovementSample sample{};
    uint32_t detail{};
    require(rgnTrajectorySample(token, .5, &sample, &detail) == rgnReady
            && detail == rgnTrajectoryReady);
    require(std::abs(sample.state.position.x - .5) < 1e-10
            && std::abs(sample.state.position.y - 1) < 1e-10
            && std::abs(sample.state.velocity.y) < 1e-10
            && std::abs(sample.acceleration.y + 8) < 1e-10 && sample.state.hostState == 9
            && !sample.hasContact && !sample.state.hasSupport);
    RgnBounds part{};
    require(rgnTrajectoryBounds(token, .25, .75, &part, &detail) == rgnReady
            && part.minimum.x >= envelope->minimum.x && part.maximum.x <= envelope->maximum.x);
    if (host.category == "values") {
        RgnReferenceSample legacy{};
        require(rgnSteeringTrajectorySample(token, .5, &legacy) == rgnReady
                && legacy.position.y == sample.state.position.y);
        require(rgnSteeringTrajectoryBounds(token, .25, .75, &part) == rgnReady);
    } else if (host.category == "boundaries") {
        RgnAnchorBoundary boundary{{.5, 0, 0}, .6, 8, {7, 1}};
        RgnMovementCheck check{};
        // Both endpoints fit; the interior is outside. Never infer from endpoints alone.
        require(rgnTrajectoryCheckBoundary(token, &boundary, &check) == rgnRefused && check.hasCheck
                && check.detail == rgnTrajectoryRefused && check.refusal == rgnMovementRefusalRange
                && check.coverage == rgnMovementWhole && check.source.identity == 7);
        boundary.radius = 1.1;
        boundary.maximumSubdivision = 0;
        require(rgnTrajectoryCheckBoundary(token, &boundary, &check) == rgnUnsupported
                && check.hasCheck && check.refusal == rgnMovementRefusalCoverage);
        boundary.radius = 2;
        require(rgnTrajectoryCheckBoundary(token, &boundary, &check) == rgnReady && check.hasCheck);
    } else if (host.category == "contracts") {
        require(rgnTrajectorySample(token, .5, nullptr, &detail) == rgnInvalid);
        require(rgnTrajectorySample(token, .5, &sample, nullptr) == rgnInvalid);
        RgnStatus foreign{};
        std::thread thread([&] {
            RgnTrajectoryInfo value{};
            foreign = rgnTrajectoryInspect(token, &value);
        });
        thread.join();
        require(foreign == rgnStale);
    } else if (host.category == "resources") {
        uint64_t remaining{};
        require(rgnSearchRemaining(token, &remaining) == rgnReady && remaining <= available);
        require(rgnSearchConsume(token, remaining + 1) == rgnWorkLimit);
        // Deliberately ignore exhaustion: the scope must still refuse READY.
    } else if (host.category == "consumers") {
        return sample.state.position.y > .9 ? rgnCollision : rgnReady;
    } else if (host.category == "scratch") {
        void* scratch{};
        require(rgnSearchScratchAllocate(token, 8193, 8, &scratch) == rgnMemoryLimit && !scratch);
    }
    return rgnReady;
}
RgnStatus prepare(Host& state, RgnPlan*& plan) {
    const auto request = input();
    const auto move = model();
    const RgnDeclaredPhase phase{request.terminal, 1, 0};
    const RgnGroundHost host{nullptr, validate, &state};
    RgnPlanReport report{};
    return rgnPrepareGroundSequence(&request, &move, 1, &phase, 1, &host, &plan, &report);
}
void run(std::string_view category) {
    require(category == "values" || category == "boundaries" || category == "contracts"
            || category == "resources" || category == "consumers");
    Host host{category};
    RgnPlan* plan{};
    const auto status = prepare(host, plan);
    require(host.calls == 1);
    if (category == "resources") {
        require(status == rgnWorkLimit && !plan);
        Host scratch{"scratch"};
        require(prepare(scratch, plan) == rgnMemoryLimit && !plan && scratch.calls == 1);
    } else if (category == "consumers")
        require(status == rgnCollision && !plan);
    else {
        require(status == rgnReady && plan);
        require(rgnPlanDestroy(plan) == rgnReady);
    }
    RgnHostMovementSample stale{};
    uint32_t detail = 99;
    require(rgnTrajectorySample(host.token, 0, &stale, &detail) == rgnStale
            && detail == rgnTrajectoryUnavailable);
    RgnMovementCheck check{};
    const RgnAnchorBoundary boundary{{}, 1, 4, {7, 1}};
    require(rgnTrajectoryCheckBoundary(host.token, &boundary, &check) == rgnStale
            && !check.hasCheck);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2 && rgnAbiVersion() == rgnAbiCurrent);
        run(argv[1]);
        std::cout << "PASS trajectory " << argv[1] << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
