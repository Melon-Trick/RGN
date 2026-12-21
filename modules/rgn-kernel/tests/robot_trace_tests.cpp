// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "support/robot_trace.h"
#include "support/robot_replay.h"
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
    const auto counts = verifyJourney(
        *replay,
        journey,
        work,
        [&](const RobotTraceTick& tick) {
            recorded = tick.observation;
            if (tick.events.empty())
                return;
            check(tick.events.size() == 1, "one flight event");
            if (tick.events.front() == manual && !waiting) {
                if (!omitTakeover)
                    journey.cancel();
            } else {
                check(tick.events.front() == available && waiting, "unknown flight event");
                waiting = false;
            }
        },
        refuse);
    acknowledged = counts.receipts;
    firstCommandRecord = counts.firstCommand;
    status = replay->status();
}
namespace {
using studio::simulation::ForceHost;

// The physical gate is shared by the automatic and explicit SDK examples.
// A pending message may only be reconciled, even after a lost response.
class FlightGate final : public MovementCommandTarget {
public:
    FlightGate(RobotTraceTrial& trial, ForceHost& target, SourceRevision& revision)
        : trial_(trial), target_(target), revision_(revision) {}
    MovementObservation observe(MovementBody body, WorkContext& context) override {
        return target_.observe(body, context);
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext& context) override {
        check(!pending_ && command.sequence() == ++submitted, "one submission per identity");
        pending_ = command.sequence();
        execution_ = command.execution();
        kind_ = command.kind();
        if (submitted == 1 && trial_.fault == FlightFault::stale)
            ++revision_.revision; // After planning, immediately before actuator validation.
        if (trial_.fault == FlightFault::refused)
            return observed({execution_,
                             *pending_,
                             ExecutionReceiptStatus::declined,
                             {ExecutionIssue::declined},
                             target_.snapshot()});
        auto receipt = target_.submit(command, context);
        if (submitted == 1 && trial_.fault == FlightFault::lost) {
            check(receipt.status == ExecutionReceiptStatus::applied,
                  "lost only after the actual effect");
            return {execution_, *pending_, ExecutionReceiptStatus::unknown, {}, {}};
        }
        return observed(receipt);
    }
    ExecutionReceipt
    reconcile(SourceRevision execution, std::uint64_t sequence, WorkContext& context) override {
        check(execution == execution_ && pending_ == sequence,
              "only the outstanding command can be reconciled");
        ++reconciled;
        return observed(target_.reconcile(execution, sequence, context));
    }
    unsigned submitted{}, reconciled{};

private:
    ExecutionReceipt observed(const ExecutionReceipt& receipt) {
        if (receipt.status != ExecutionReceiptStatus::unknown) {
            check(receipt.observation && receipt.sequence == pending_
                      && receipt.execution == execution_,
                  "resolved receipt identity");
            const auto& o = *receipt.observation;
            trial_.settled.push_back({kind_,
                                      receipt.execution,
                                      o.source,
                                      receipt.sequence,
                                      o.version,
                                      receipt.status,
                                      receipt.problem.issue,
                                      receipt.problem.movement,
                                      o.state,
                                      o.time,
                                      o.owner});
            pending_.reset();
        }
        return receipt;
    }
    RobotTraceTrial& trial_;
    ForceHost& target_;
    SourceRevision& revision_;
    std::optional<std::uint64_t> pending_;
    SourceRevision execution_{};
    MovementCommandKind kind_{};
};

struct ActiveFlight : FlightLeg {
    WorkBudget grant{logic.work.limit()};
    WorkContext physical{grant, logic.memory};
    FlightGate gate{trial, target, revision};
    bool resumed{}, cancelled{};
    explicit ActiveFlight(FlightLeg leg) : FlightLeg(leg) {}
    void tick(unsigned i, double step) {
        if (journey.finished())
            return;
        using Clock = std::chrono::steady_clock;
        const auto start = timing ? Clock::now() : Clock::time_point{};
        const bool preparing = trial.settled.empty();
        if (target.stopping())
            target.safetyTick(step, physical);
        RobotTraceTick input{
            MissionTime{i}, target.snapshot(), step, logic.work.limit() - logic.work.used()};
        if (resumed) {
            input.events = {&RobotTraceTrial::available, 1};
            resumed = false;
        }
        if (trial.fault == FlightFault::takeover && gate.submitted == 2 && !cancelled) {
            check(input.observation.owner && input.observation.time > 0,
                  "take over only during observed motion");
            input.events = {&RobotTraceTrial::manual, 1};
            journey.cancel();
            cancelled = true;
        }
        const auto result = [&] {
            if (!trial.automatic)
                return journey.tick(input.now, input.observation, step, logic);
            if (trial.writer)
                return journey.tick(input.now,
                                    input.observation,
                                    step,
                                    logic,
                                    gate,
                                    physical,
                                    *trial.writer,
                                    input.events);
            return journey.tick(input.now, input.observation, step, logic, gate, physical);
        }();
        if (!trial.automatic) {
            trial.writer->tick(input, result, journey.problem());
            if (const auto* pending = journey.pendingMovement()) {
                const auto receipt =
                    result.command
                        ? gate.submit(*result.command, physical)
                        : gate.reconcile(pending->execution(), pending->sequence(), physical);
                const auto remaining = logic.work.limit() - logic.work.used();
                const auto update = journey.receiveMovement(receipt, logic.work);
                trial.writer->receipt({receipt, remaining}, update);
                check(update.status == DecisionStatus::ready, "deliver each observation once");
            }
        }
        if (timing)
            (preparing ? timing->throughFirst : timing->afterFirst) +=
                std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start);
        if (result.status == DecisionStatus::waitingForObservation) {
            check(waiting, "one delayed route input");
            waiting = false;
            resumed = true;
        } else
            check(result.status == DecisionStatus::ready || journey.finished(),
                  "bounded fault handling");
    }
    void finish() {
        check(journey.finished() && !journey.pendingMovement() && !target.snapshot().owner
                  && trial.settled.size() == gate.submitted,
              "terminal fault handling releases ownership");
        trial.acknowledged = gate.submitted + gate.reconciled;
        if (trial.writer) {
            trial.status = trial.writer->finish(journey);
            trial.written = trial.writer->bytes().size();
        }
        if (!trial.fault)
            return;
        check(!trial.settled.empty(), "fault delivered");
        const auto& last = trial.settled.back();
        if (trial.fault == FlightFault::lost) {
            check(journey.phase() == RobotJourneyPhase::arrived && journey.arrival()
                      && journey.arrival()->state == target.snapshot().state && gate.reconciled == 1
                      && gate.submitted == 18 && target.appliedCommands == gate.submitted,
                  "recover once after lost receipt");
        } else if (trial.fault == FlightFault::takeover) {
            check(journey.phase() == RobotJourneyPhase::cancelled && !journey.arrival()
                      && journey.stopped() && last.kind == MovementCommandKind::interrupt
                      && last.state.velocity == Vec3{} && gate.submitted == 3 && gate.reconciled > 0
                      && target.appliedCommands == 2,
                  "takeover requires observed braking and no further drive");
        } else {
            check(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                      && last.disposition == ExecutionReceiptStatus::declined && gate.submitted == 1
                      && !target.appliedCommands && !target.physicsSteps && !gate.reconciled,
                  "declined begin must not move or arrive");
            check(trial.fault == FlightFault::stale
                      ? last.movement == MovementStatus::stale && last.world == revision
                      : last.issue == ExecutionIssue::declined,
                  "preserve the actual failure");
        }
    }
};
}

void exerciseFlights(FlightLeg primary,
                     std::optional<FlightLeg> secondary,
                     double step,
                     unsigned maximumPolls) {
    ActiveFlight first(primary);
    std::optional<ActiveFlight> second;
    if (secondary)
        second.emplace(*secondary);
    bool simultaneous = false;
    for (unsigned i = 0; i < maximumPolls; ++i) {
        first.tick(i, step);
        if (second) {
            second->tick(i, step);
            auto a = first.target.snapshot().owner, b = second->target.snapshot().owner;
            if (a && b) {
                check(*a != *b, "distinct active flight authorities");
                simultaneous = true;
            }
        }
        if (first.journey.finished() && (!second || second->journey.finished()))
            break;
    }
    first.finish();
    if (second) {
        second->finish();
        if (first.journey.arrival() && second->journey.arrival())
            check(simultaneous, "both bodies held authority during the same poll");
    }
}

void RobotTraceTrial::exercise(RobotJourney& journey,
                               ForceHost& target,
                               SourceRevision& revision,
                               bool& waiting,
                               WorkContext& logic,
                               double step,
                               unsigned maximumPolls) {
    exerciseFlights({*this, journey, target, revision, waiting, logic}, {}, step, maximumPolls);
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
    const auto exercise = [&](FlightFault fault) {
        std::array<std::byte, capacity> recorded{};
        std::array<std::byte, 1> tiny{};
        RobotTraceTrial explicitRun{buffer}, automaticRun{recorded}, shortRun{tiny};
        automaticRun.automatic = shortRun.automatic = true;
        for (auto* trial : {&explicitRun, &automaticRun, &shortRun}) {
            trial->origin = 32;
            trial->floor = -132;
            trial->fault = fault;
            run(*trial);
        }
        check(explicitRun.status == Status::complete && explicitRun.settled == automaticRun.settled
                  && explicitRun.acknowledged == automaticRun.acknowledged,
              "identical automatic and explicit evidence");
        const auto data = Bytes(buffer).first(explicitRun.written);
        check(automaticRun.status == Status::complete
                  && std::ranges::equal(data, Bytes(recorded).first(automaticRun.written)),
              "same decisions, events and receipt credits");
        check(shortRun.status == Status::byteLimit && shortRun.settled == explicitRun.settled
                  && shortRun.acknowledged == explicitRun.acknowledged,
              "capture failure cannot interrupt actuation");
        const auto records = compare(data, Status::complete, explicitRun.acknowledged);
        if (fault == FlightFault::takeover) {
            RobotReplay replay(data, buffer.size());
            RobotTraceTrial omitted{{}, &replay};
            omitted.omitTakeover = true;
            run(omitted);
            check(omitted.status == Status::decisionMismatch && omitted.acknowledged == 2,
                  "missing takeover diverges before the stop receipt");
        }
        std::printf("flight %u settled=%zu receipts=%zu records=%zu bytes=%zu\n",
                    unsigned(fault),
                    explicitRun.settled.size(),
                    explicitRun.acknowledged,
                    records,
                    data.size());
        return data;
    };
    constexpr std::array faults{
        FlightFault::lost, FlightFault::stale, FlightFault::refused, FlightFault::takeover};
    if (mode == "robot-trace-export") {
        check(argc == 3 || argc == 4, "explicit export path and optional failure");
        Bytes data;
        if (argc == 4) {
            constexpr std::array<std::string_view, 4> names{"lost", "stale", "refused", "takeover"};
            const auto found = std::ranges::find(names, argv[3]);
            check(found != names.end(), "unknown flight failure");
            data = exercise(faults[found - names.begin()]);
        } else
            data = capture(32, 1);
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
    } else if (mode == "robot-trace-faults") {
        for (const auto fault : faults)
            exercise(fault);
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
