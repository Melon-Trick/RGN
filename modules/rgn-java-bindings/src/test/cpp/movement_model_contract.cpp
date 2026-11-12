// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "movement/model.h"
#include <rgn/movement/movement_sequence.h>
#include <array>
#include <cstdio>
#include <source_location>
#include <stdexcept>
#include <string_view>
#include <thread>

using namespace rgn;
namespace {
constexpr uint64_t credits = 1000000, bytes = 65536;
void require(bool ok, std::source_location at = std::source_location::current()) {
    if (!ok)
        throw std::runtime_error("movement model line " + std::to_string(at.line()));
}
RgnSteeringKey key(std::string_view text) {
    return {text.data(), text.size()};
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
struct Catalogue {
    RgnMovementCatalogue* value{};
    explicit Catalogue(const RgnMovementModel* shared = nullptr) {
        RgnMovementDescription description{};
        description.maximumSpeed = 10;
        description.maximumAcceleration = 20;
        description.maximumRange = 10;
        description.maximumDuration = 10;
        description.costPerSecond = 1;
        description.metric = rgnSpatial;
        description.contact = rgnEndpointSupport;
        description.endpoints = rgnSupportForbidden;
        const double duration = 1;
        const RgnMovementCatalogueRow row{
            key("one"), {{3, 1}, shared ? nullptr : &description, shared}, {10, &duration, 1}};
        RgnMovementCatalogueInput input{};
        input.revision = {4, 1};
        input.entries = &row;
        input.entryCount = input.maximumEntries = input.maximumDurations = 1;
        input.maximumKeyBytes = 3;
        input.maximumBytes = input.conversionBytes = bytes;
        input.work = credits;
        RgnMovementCatalogueReport report{};
        require(rgnMovementCatalogueCreate(&input, &value, &report) == rgnReady && value);
    }
    ~Catalogue() {
        if (value)
            (void)rgnMovementCatalogueDestroy(value);
    }
    void capture(Model& model, uint64_t cap = bytes) {
        require(
            rgnMovementCatalogueCaptureModel(value, key("one"), 3, cap, &model.value, &model.report)
            == rgnReady);
    }
    void close() {
        require(rgnMovementCatalogueDestroy(value) == rgnReady);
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
RgnStatus predict(void*,
                  const RgnHostMovementRequest*,
                  const RgnVec3*,
                  uint64_t,
                  RgnHostMovementPrediction*,
                  uint64_t* work) {
    *work = 0;
    return rgnUnsupported;
}
RgnStatus sample(void*,
                 const RgnHostMovementCandidate*,
                 double,
                 uint64_t,
                 RgnHostMovementSample*,
                 uint64_t* work) {
    *work = 0;
    return rgnUnsupported;
}
RgnStatus enclose(
    void*, const RgnHostMovementCandidate*, double, double, uint64_t, RgnBounds*, uint64_t* work) {
    *work = 0;
    return rgnUnsupported;
}
struct Loan {
    RgnMovementModel* model{};
    unsigned calls{};
};
RgnStatus loan(void* user) {
    auto& value = *static_cast<Loan*>(user);
    RgnMovementModelReport report{};
    require(rgnMovementModelInspect(value.model, &report) == rgnReentrant);
    require(rgnMovementModelDestroy(value.model) == rgnReentrant);
    ++value.calls;
    return rgnReady;
}
void hosted(Model& model, Loan* root = nullptr) {
    RgnHostMovementDefinition definition{};
    definition.model = {3, 1};
    definition.predict = predict;
    definition.evaluate = sample;
    definition.enclose = enclose;
    definition.user = root;
    if (root)
        definition.borrowCallbacks = loan;
    uint64_t retained{};
    require(rgnHostMovementModelCreate(&definition, bytes, &model.value, &retained) == rgnReady);
    require(rgnMovementModelInspect(model.value, &model.report) == rgnReady);
    if (root)
        root->model = model.value;
}
void values() {
    Catalogue catalogue;
    Model declared;
    catalogue.capture(declared);
    require(declared.report.model.identity == 3 && declared.report.model.revision == 1
            && declared.report.detail == rgnTrajectoryReady && declared.report.handleBytes
            && !declared.report.work && !declared.report.conversionPeakBytes);
    require(rgnMovementModelBorrowCallbacks(declared.value) == rgnAbsent);
    catalogue.close();
    RgnMovementModelReport copied{};
    require(rgnMovementModelInspect(declared.value, &copied) == rgnReady
            && copied.handleBytes == declared.report.handleBytes);
    Model sampled;
    require(Trace{}.create(sampled) == rgnReady && sampled.report.detail == rgnTrajectoryReady
            && sampled.report.work > 1 && sampled.report.conversionPeakBytes > 0);
    require(rgnMovementModelBorrowCallbacks(sampled.value) == rgnAbsent);
    Model host;
    Loan root;
    hosted(host, &root);
    require(rgnMovementModelBorrowCallbacks(host.value) == rgnReady && root.calls == 1);
}
void contracts() {
    RgnMovementModelReport report{};
    report.work = 99;
    require(rgnMovementModelInspect(nullptr, &report) == rgnInvalid && !report.work);
    require(rgnMovementModelDestroy(nullptr) == rgnInvalid);
    Catalogue catalogue;
    Model missing;
    require(rgnMovementCatalogueCaptureModel(
                catalogue.value, key("bad"), 3, bytes, &missing.value, &missing.report)
                == rgnAbsent
            && !missing.value && !missing.report.handleBytes);
    require(rgnMovementCatalogueCaptureModel(
                catalogue.value, key("one"), 2, bytes, &missing.value, &missing.report)
            == rgnMemoryLimit);
    Trace trace;
    trace.move.firstStep = 1;
    require(trace.create(missing) == rgnInvalid && !missing.value);
    trace.move.firstStep = 0;
    trace.move.contact = 999;
    require(trace.create(missing) == rgnInvalid && !missing.value
            && missing.report.detail == rgnTrajectoryInvalidInput);
    Model host;
    hosted(host);
    require(rgnMovementModelBorrowCallbacks(host.value) == rgnUnsupported);
}
void resources() {
    Catalogue catalogue;
    Model baseline;
    catalogue.capture(baseline);
    const auto cap = baseline.report.handleBytes;
    Model exact;
    catalogue.capture(exact, cap);
    Model reduced;
    require(rgnMovementCatalogueCaptureModel(
                catalogue.value, key("one"), 3, cap - 1, &reduced.value, &reduced.report)
                == rgnMemoryLimit
            && !reduced.value && reduced.report.handleBytes == cap);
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
    Catalogue catalogue;
    Model first, second;
    catalogue.capture(first);
    catalogue.capture(second);
    first.close(); // Independent shares must not mutually prevent destruction.
    catalogue.close();
    RgnStatus other{}, destroy{};
    std::thread thread([&] {
        RgnMovementModelReport report{};
        report.work = 9;
        other = rgnMovementModelInspect(second.value, &report);
        require(!report.work);
        destroy = rgnMovementModelDestroy(second.value);
    });
    thread.join();
    require(other == rgnWrongThread && destroy == rgnWrongThread);
    second.close();
    Model host, captured;
    Loan root;
    hosted(host, &root);
    Catalogue external(host.value);
    external.capture(captured);
    external.close();
    require(rgnMovementModelDestroy(host.value) == rgnAuthorityUnresolved);
    require(rgnMovementModelBorrowCallbacks(captured.value) == rgnReady && root.calls == 1);
    captured.close();
    host.close();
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
    Model declared, sampled;
    {
        Catalogue catalogue;
        catalogue.capture(declared);
    }
    require(Trace{}.create(sampled) == rgnReady);
    World world;
    WorkBudget work(credits);
    const MovementState initial{{0, 0, 0}, {1, 0, 0}, {}, 8};
    const MovementState middle{{1, 0, 0}, {1, 0, 0}, {}, 8};
    const MovementState terminal{{2, 0, 0}, {1, 0, 0}, {}, 8};
    const std::array<MovementPhase, 2> phases{
        {{sampled.value->model, {}, 1, middle}, {declared.value->model, {}, 1, terminal}}};
    auto prepared = MovementSequenceBuilder()
                        .phases(phases)
                        .checks({bytes, 1e-7, 1e-7})
                        .limits({2, bytes, bytes})
                        .prepare({initial, terminal, {42}},
                                 world,
                                 nullptr,
                                 {9, 1},
                                 work,
                                 *std::pmr::new_delete_resource());
    require(prepared.status == MovementStatus::ready && prepared.sequence
            && prepared.sequence->phases().size() == 2 && prepared.sequence->cost() == 3
            && world.validations == 2);
    // Native immutable model references outlive both transport owners.
    sampled.close();
    declared.close();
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
