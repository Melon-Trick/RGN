// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "movement/model.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_sequence.h>
#include <array>
#include <cstdio>
#include <optional>
#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>

using namespace rgn;
namespace {
constexpr uint64_t credits = 1000000, bytes = 65536;
void require(bool ok, std::source_location at = std::source_location::current()) {
    if (!ok)
        throw std::runtime_error("movement model line " + std::to_string(at.line()));
}
struct Model {
    RgnMovementModel* value{};
    RgnMovementModelReport report{};
    ~Model() {
        if (value)
            (void)rgnMovementModelDestroy(value);
    }
    void close() {
        require(rgnMovementModelDestroy(value) == rgnReady);
        value = nullptr;
    }
};
struct Trace {
    RgnSampledMove move{};
    RgnSampledStep step{};
    Trace() {
        move.model = {3, 1};
        move.initial = {{0, 0, 0}, {1, 0, 0}, 0, 8, 0, 0};
        move.stepCount = 1;
        move.maximumBytes = bytes;
        move.cost = 2;
        move.priority = 7;
        move.contact = rgnEndpointSupport;
        step.terminal = {{1, 0, 0}, {1, 0, 0}, 0, 8, 0, 0};
        step.sweep = {{0, 0, 0}, {1, 0, 0}};
    }
    RgnStatus create(Model& model,
                     uint64_t work = credits,
                     uint64_t scratch = bytes,
                     uint64_t handle = bytes) {
        return rgnSampledMovementModelCreate(
            &move, &step, 1, {7, 1}, 42, work, scratch, handle, &model.value, &model.report);
    }
};
void values() {
    Model sampled;
    require(Trace{}.create(sampled) == rgnReady && sampled.report.detail == rgnTrajectoryReady
            && sampled.report.work > 1 && sampled.report.conversionPeakBytes > 0);
    RgnMovementModelReport copied{};
    require(rgnMovementModelInspect(sampled.value, &copied) == rgnReady
            && copied.model.identity == 3 && copied.model.revision == 1
            && copied.handleBytes == sampled.report.handleBytes
            && copied.work == sampled.report.work);
}
void contracts() {
    RgnMovementModelReport report{};
    report.work = 99;
    require(rgnMovementModelInspect(nullptr, &report) == rgnInvalid && !report.work);
    require(rgnMovementModelDestroy(nullptr) == rgnInvalid);
    Model missing;
    Trace trace;
    trace.move.firstStep = 1;
    require(trace.create(missing) == rgnInvalid && !missing.value);
    trace.move.firstStep = 0;
    trace.move.contact = 999;
    require(trace.create(missing) == rgnInvalid && !missing.value
            && missing.report.detail == rgnTrajectoryInvalidInput);
}
void resources() {
    Model sampled;
    Trace trace;
    require(trace.create(sampled) == rgnReady);
    const auto report = sampled.report;
    Model precise;
    require(trace.create(precise, report.work, report.conversionPeakBytes, report.handleBytes)
            == rgnReady);
    Model refused;
    require(trace.create(refused, report.work - 1) == rgnWorkLimit && !refused.value);
    require(trace.create(refused, credits, report.conversionPeakBytes - 1) == rgnMemoryLimit
            && !refused.value && refused.report.work == 1);
    require(trace.create(refused, credits, bytes, report.handleBytes - 1) == rgnMemoryLimit
            && !refused.value && !refused.report.work);
    trace.move.maximumBytes = 0;
    require(trace.create(refused) == rgnMemoryLimit && !refused.value
            && refused.report.detail == rgnTrajectoryMemoryLimit);
}
void ownership() {
    Model sampled;
    require(Trace{}.create(sampled) == rgnReady);
    RgnStatus inspect{}, destroy{};
    RgnMovementModelReport report{};
    report.work = 9;
    std::thread foreign([&] {
        inspect = rgnMovementModelInspect(sampled.value, &report);
        destroy = rgnMovementModelDestroy(sampled.value);
    });
    foreign.join();
    require(inspect == rgnWrongThread && destroy == rgnWrongThread && !report.work);
    auto dependency = sampled.value->model;
    sampled.close();
    require(dependency->revision() == SourceRevision{3, 1});
}
class World final : public MovementWorld {
public:
    unsigned validations{};
    SourceRevision revision() const noexcept override {
        return {7, 1};
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        require(context.work.consume(1));
        const auto bound = trajectory.bounds(0, trajectory.duration());
        const auto end = trajectory.sample(trajectory.duration());
        require(bound.status == MovementStatus::ready && bound.bounds
                && end.status == MovementStatus::ready
                && end.sample.position == candidate.request().terminal.position);
        ++validations;
        return {MovementStatus::ready,
                MovementRefusal::none,
                MovementCoverage::wholeMovement,
                revision()};
    }
};
void consumers() {
    auto declared = MovementBuilder()
                        .kinematics({10, 20, 10, 10}, MovementMetric::spatial)
                        .objective({1, 0, 0})
                        .contacts(MovementContact::endpointSupport, EndpointSupport::forbidden)
                        .velocityTransfer(std::nullopt)
                        .controlAcceleration(std::nullopt)
                        .build({3, 1});
    require(declared.status == MovementStatus::ready && declared.model);
    Model sampled;
    require(Trace{}.create(sampled) == rgnReady);
    World world;
    WorkBudget work(credits);
    const MovementState initial{{0, 0, 0}, {1, 0, 0}, {}, 8};
    const MovementState middle{{1, 0, 0}, {1, 0, 0}, {}, 8};
    const MovementState terminal{{2, 0, 0}, {1, 0, 0}, {}, 8};
    auto prepared = [&] {
        const std::array<MovementPhase, 2> phases{
            {{sampled.value->model, {}, 1, middle}, {declared.model, {}, 1, terminal}}};
        return MovementSequenceBuilder()
            .phases(phases)
            .checks({bytes, 1e-7, 1e-7})
            .limits({2, bytes, bytes})
            .prepare({initial, terminal, {42}},
                     world,
                     nullptr,
                     {9, 1},
                     work,
                     *std::pmr::new_delete_resource());
    }();
    require(prepared.status == MovementStatus::ready && prepared.sequence
            && prepared.sequence->phases().size() == 2 && prepared.sequence->cost() == 3
            && world.validations == 2);
    // The sequence retains both models after the input references close.
    sampled.close();
    declared.model.reset();
    require(prepared.sequence->phases()[0].model->revision() == SourceRevision{3, 1}
            && prepared.sequence->phases()[1].candidate.request().initial == middle);
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2);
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
        std::printf("PASS movement model %s\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
