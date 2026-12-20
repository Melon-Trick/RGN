// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/robot_trace.h"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <cstdio>

namespace rgn_tests {
using namespace rgn;
namespace {
using Bytes = std::span<const std::byte>;
using Status = RobotTraceStatus;
constexpr std::size_t capacity = 32768;
void check(bool value, const char* why) {
    if (!value)
        throw std::runtime_error(why);
}

// The versioned test provider has two directed edges and a fixed free-space
// actuator. Store the resolved scalar inputs, rather than a C++ object image.
// Decimal conversion is locale independent and round trips binary64 values.
class Fields {
    std::array<char, 1024> storage_;
    std::size_t size_{};

public:
    void put(std::string_view text) {
        check(text.size() + 1 <= storage_.size() - size_, "metadata bound");
        std::copy(text.begin(), text.end(), storage_.data() + size_);
        size_ += text.size();
        storage_[size_++] = ' ';
    }
    template <class T>
        requires std::is_arithmetic_v<T>
    void put(T value) {
        check(size_ < storage_.size(), "metadata number capacity");
        auto [end, error] =
            std::to_chars(storage_.data() + size_, storage_.data() + storage_.size() - 1, value);
        check(error == std::errc{}, "metadata number bound");
        *end = ' ';
        size_ = end - storage_.data() + 1;
    }
    void add(auto... values) {
        (put(values), ...);
    }
    Bytes bytes() const {
        return std::as_bytes(std::span(storage_.data(), size_));
    }
};

const char* name(Status s) {
    switch (s) {
        case Status::ready:
            return "ready";
        case Status::complete:
            return "complete";
        case Status::invalid:
            return "invalid";
        case Status::unsupportedVersion:
            return "unsupportedVersion";
        case Status::byteLimit:
            return "byteLimit";
        case Status::missingData:
            return "missingData";
        case Status::decisionMismatch:
            return "decisionMismatch";
        case Status::commandMismatch:
            return "commandMismatch";
        case Status::receiptMismatch:
            return "receiptMismatch";
        case Status::terminalMismatch:
            return "terminalMismatch";
    }
    throw std::runtime_error("unknown trace result");
}

void validate(const RobotTraceScenario& v) {
    check(v.schema == RobotTraceTrial::schema && v.body.value == 1
              && v.world == SourceRevision{7, 2} && v.metresPerUnit == 1
              && v.secondsPerTimeUnit == 1,
          "unsupported flight scenario");
}
}

void RobotTraceTrial::decode() {
    check(replay->status() == Status::ready, name(replay->status()));
    const auto& scene = replay->scenario();
    validate(scene);
    const auto bytes = scene.geometry;
    const auto* cursor = reinterpret_cast<const char*>(bytes.data());
    const auto* end = cursor + bytes.size();
    for (auto* value : {&origin, &duration, &floor}) {
        auto [next, error] = std::from_chars(cursor, end, *value);
        check(error == std::errc{} && next != end && *next == ' ' && std::isfinite(*value),
              "geometry scalar");
        cursor = next + 1;
    }
    check(std::abs(origin) <= 1e6 && duration >= .5 && duration <= 2 && floor <= -1
              && floor >= -1e6,
          "unsupported flight range");
}

void RobotTraceTrial::prepare(const NavigationConfiguration& config,
                              const studio::simulation::ForceBodySettings& a) {
    const auto& v = config.values();
    Fields profile, geometry;
    profile.add(v.strategy,
                v.search.maximumStates,
                v.search.maximumQueuedEntries,
                v.search.maximumBytes,
                v.checks.maximumBytes,
                v.checks.positionTolerance,
                v.checks.velocityTolerance,
                v.sequence.maximumPhases,
                v.sequence.maximumScratchBytes,
                v.sequence.maximumRetainedBytes,
                v.execution.positionTolerance,
                v.execution.velocityTolerance,
                v.execution.timeTolerance,
                v.execution.maximumStep,
                v.execution.maximumSamplingBytes,
                v.maximumPathBytes,
                v.incremental->maximumScratchBytes,
                v.incremental->maximumChangedStates);
    profile.add("cubic-spatial-no-support",
                4,
                1,
                limits.maximumSpeed,
                limits.maximumAcceleration,
                limits.maximumRange,
                limits.maximumDuration,
                objective.costPerSecond,
                objective.fixedCost,
                objective.priority);
    profile.add("force-free-space",
                a.mass,
                a.maximumForce,
                a.maximumImpulseSpeed,
                a.brakingAcceleration,
                a.contactTimeTolerance,
                a.contactPositionTolerance,
                a.impulseSpeedTolerance,
                a.samplingBytes,
                a.settlingSpeedTolerance);
    geometry.add(origin,
                 duration,
                 floor,
                 "zero-gravity",
                 "half",
                 .2,
                 .5,
                 .2,
                 "empty",
                 "chain",
                 22,
                 1,
                 0,
                 1,
                 2,
                 "unit-x",
                 "graph",
                 900,
                 1,
                 "request",
                 17,
                 1,
                 "goal",
                 17);
    const RobotTraceScenario scenario{schema,
                                      config.provenance().effective,
                                      {7, 2},
                                      {1},
                                      1,
                                      1,
                                      profile.bytes(),
                                      geometry.bytes()};
    if (!replay)
        writer.emplace(storage, scenario);
    else {
        const auto& input = replay->scenario();
        check(input.profile == scenario.profile
                  && std::ranges::equal(input.configuration, scenario.configuration)
                  && std::ranges::equal(input.geometry, scenario.geometry),
              "scenario differs from the resolved fixture");
    }
}

void RobotTraceTrial::verify(RobotJourney& journey,
                             WorkContext& work,
                             bool& waiting,
                             std::optional<MovementObservation>& recorded) {
    while (auto input = replay->next()) {
        if (auto tick = std::get_if<RobotTraceTick>(&*input)) {
            if (!tick->events.empty()) {
                check(tick->events.size() == 1 && tick->events.front() == available && waiting,
                      "unknown flight event");
                waiting = false;
            }
            recorded = tick->observation;
            check(tick->availableWork <= work.work.limit(), "host tick grant");
            WorkBudget grant(refuse ? 0 : tick->availableWork);
            WorkContext limited{grant, work.memory};
            const auto result = journey.tick(tick->now, *recorded, tick->step, limited);
            if (result.command && !firstCommandRecord)
                firstCommandRecord = replay->record();
            replay->verify(result, journey.problem());
        } else if (auto value = std::get_if<RobotTraceReceipt>(&*input)) {
            ++acknowledged;
            check(value->availableWork <= work.work.limit(), "host receipt grant");
            WorkBudget grant(value->availableWork);
            replay->verify(journey.receiveMovement(value->receipt, grant));
        } else {
            replay->verify(journey);
        }
    }
    status = replay->status();
}
void robotTraceContracts(int argc, char** argv, void (*run)(RobotTraceTrial&)) {
    const std::string_view mode = argv[1];
    std::array<std::byte, capacity> buffer{};
    const auto capture = [&](double origin = 0, double duration = 1, bool lost = false) {
        RobotTraceTrial trial{buffer};
        trial.origin = origin;
        trial.duration = duration;
        trial.floor = -100 - origin;
        trial.loseReceipt = lost;
        run(trial);
        check(trial.status == Status::complete && trial.written > 0, "complete capture");
        return Bytes(buffer).first(trial.written);
    };
    const auto compare = [&](Bytes data, Status expected, std::size_t receipts) {
        RobotReplay replay(data, buffer.size());
        RobotTraceTrial trial{{}, &replay};
        trial.changeCommand = expected == Status::commandMismatch;
        trial.refuse = expected == Status::decisionMismatch;
        run(trial);
        check(trial.status == expected && trial.acknowledged == receipts,
              "replay outcome and receipt count");
        if (trial.changeCommand)
            check(trial.firstCommandRecord && trial.firstCommandRecord == replay.record(),
                  "first changed command");
        if (trial.refuse)
            check(replay.record() == 1, "first refused tick");
        const auto record = replay.record();
        check(!replay.next() && replay.status() == expected && replay.record() == record,
              "terminal replay cannot advance");
        return record;
    };
    const auto simulate = [&](Bytes data) {
        RobotReplay source(data, capacity);
        RobotTraceTrial trial{{}, &source};
        trial.simulationStep = .0625;
        run(trial);
        check(source.record() == 0 && trial.acknowledged == 0
                  && trial.effects == 2 + std::uint64_t(32 * trial.duration)
                  && trial.physicsSteps > 0,
              "new 16 Hz control loop independent of recorded effects");
        std::printf(
            "force-free-space v1 at 16 Hz: %llu effects, %llu physics steps, zero replayed receipts\n",
            (unsigned long long)trial.effects,
            (unsigned long long)trial.physicsSteps);
    };
    if (mode == "robot-trace-export") {
        check(argc == 3, "explicit export path");
        const auto data = capture(32, 1);
        std::ofstream out(argv[2], std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()), data.size());
        out.close();
        check(bool(out), "write flight trace");
        std::printf("exported %zu bytes\n", data.size());
    } else if (mode == "robot-trace-replay" || mode == "robot-trace-simulate") {
        check(argc == 3 || argc == 4, "explicit replay path and optional experiment");
        const std::string_view experiment = argc == 4 ? argv[3] : "";
        check(experiment.empty() || experiment == "changed-cost" || experiment == "no-work",
              "unknown replay experiment");
        std::ifstream in(argv[2], std::ios::binary | std::ios::ate);
        const auto size = in.tellg();
        check(size > 0 && size <= std::streamoff(capacity), "bounded flight trace");
        in.seekg(0);
        in.read(reinterpret_cast<char*>(buffer.data()), size);
        check(bool(in), "read flight trace");
        if (mode == "robot-trace-simulate") {
            check(experiment.empty(), "simulation takes only the initial scene");
            simulate(Bytes(buffer).first(size));
            return;
        }
        RobotReplay replay(Bytes(buffer).first(size), capacity);
        RobotTraceTrial trial{{}, &replay};
        trial.changeCommand = experiment == "changed-cost";
        trial.refuse = experiment == "no-work";
        run(trial);
        std::printf("record %zu status %s receipts %zu\n",
                    replay.record(),
                    name(trial.status),
                    trial.acknowledged);
        check(trial.status == Status::complete, "portable replay");
    } else if (mode == "robot-trace-roundtrip") {
        for (double duration : {.5, 1., 2.}) {
            const auto data = capture(32 * duration, duration);
            compare(data, Status::complete, 2 + std::size_t(16 * duration));
            simulate(data);
        }
    } else if (mode == "robot-trace-divergence") {
        const auto data = capture();
        compare(data, Status::decisionMismatch, 0);
        compare(data, Status::commandMismatch, 0);
        compare(data.first(data.size() - 1), Status::missingData, 18);
        compare(Bytes(buffer).first(data.size() + 1), Status::invalid, 18);
    } else if (mode == "robot-trace-receipts") {
        const auto data = capture(0, 1, true);
        compare(data, Status::complete, 19);
        compare(data, Status::commandMismatch, 0);
        compare(data, Status::decisionMismatch, 0);
    } else if (mode == "robot-trace-order") {
        const auto data = capture();
        RobotReplay reader(data, capacity);
        check(reader.next().has_value() && !reader.next() && reader.status() == Status::invalid,
              "verify before advancing");
        RobotReplay other(data, capacity);
        check(other.verify(RobotMovementUpdate{}) == Status::invalid, "no unsolicited receipt");
        std::array<std::byte, 2048> scratch{};
        RobotTraceWriter orphan(scratch, reader.scenario());
        orphan.receipt(RobotTraceReceipt{}, RobotMovementUpdate{});
        RobotReplay pending(orphan.bytes(), capacity);
        check(!pending.next() && pending.status() == Status::receiptMismatch,
              "receipt before command");
    } else if (mode == "robot-trace-limits") {
        const auto data = capture();
        check(RobotReplay(data, data.size() - 1).status() == Status::byteLimit, "one byte over");
        RobotReplay valid(data, data.size());
        check(valid.status() == Status::ready, "exact reader limit");
        std::array<std::byte, 2048> scratch{};
        RobotTraceWriter gap(scratch, valid.scenario());
        gap.missing();
        RobotReplay missing(gap.bytes(), capacity);
        check(!missing.next() && missing.status() == Status::missingData, "explicit missing event");
        buffer[8] = std::byte{2};
        check(RobotReplay(data, capacity).status() == Status::unsupportedVersion,
              "unknown version");
        buffer[0] = std::byte{};
        check(RobotReplay(data, capacity).status() == Status::invalid, "wrong magic");
        for (const auto size : {std::size_t{0}, std::size_t{1024}, data.size() - 1, data.size()}) {
            RobotTraceTrial trial{std::span(buffer).first(size)};
            run(trial);
            check(trial.status == (size == data.size() ? Status::complete : Status::byteLimit)
                      && trial.written <= size,
                  "capture bound without affecting arrival");
        }
    } else
        throw std::runtime_error("unknown trace operation");
    std::printf("%s passed\n", argv[1]);
}
}
