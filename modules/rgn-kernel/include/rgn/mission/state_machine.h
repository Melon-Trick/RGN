// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/condition.h>
#include <chrono>
#include <compare>
#include <span>
#include <variant>

namespace rgn {
namespace mission_detail {
struct MachineStorage;
struct InstanceStorage;
}
struct MissionSubmachine;
struct MissionActionBinding;
struct MissionActionPoll;
struct MissionActionReceipt;
enum class MissionActionPhase;

struct MissionStateId {
    std::uint64_t value;
    friend auto operator<=>(MissionStateId, MissionStateId) = default;
};

struct MissionEventId {
    std::uint64_t value;
    friend auto operator<=>(MissionEventId, MissionEventId) = default;
};

struct MissionFactId {
    std::uint64_t value;
    friend auto operator<=>(MissionFactId, MissionFactId) = default;
};

// Fixed-width values with exact typed equality. Real values must be finite.
// Unit is a value. A disengaged optional represents an absent fact.
enum class MissionValueKind {
    unit,
    boolean,
    integer,
    real
};
using MissionValue = std::variant<std::monostate, bool, std::int64_t, double>;
using MissionTime = std::chrono::nanoseconds;

struct MissionEvent {
    MissionEventId id;
    MissionValue value;
};

struct MissionFactWrite {
    MissionFactId id;
    std::optional<MissionValue> value;
};

struct MissionValueMatch {
    // An absent source selects the event payload.
    std::optional<MissionFactId> source;
    MissionValue equals;
};

enum class MissionHistory {
    none,
    shallow,
    deep
};
enum class MissionEntry {
    initial,
    history
};

struct MissionTransition {
    MissionStateId from;
    MissionEventId event;
    MissionStateId to;
    std::int32_t priority{};
    std::optional<MissionValueMatch> match;
    std::optional<Condition> guard;
    MissionEntry entry{MissionEntry::initial};
};

struct StateMachineLimits {
    std::size_t maximumStates, maximumEvents, maximumFacts, maximumTransitions, maximumWrites;
    std::size_t maximumBytes;
    // Number of parent links above a leaf. Zero permits flat definitions.
    std::size_t maximumNesting{};
    std::size_t maximumTimers{};
    std::size_t maximumSubmachines{}, maximumPorts{};
    std::size_t maximumActionBindings{}, maximumActionOutputs{};
};

struct MissionInstanceLimits {
    std::size_t maximumQueuedEvents, maximumBytes, maximumScratchBytes;
    std::size_t maximumActiveTimers{};
    std::size_t maximumSubmachineDepth{};
};

enum class MissionOutcome {
    blocked,
    idle,
    terminal,
    ignored,
    transitioned
};
enum class MissionPostStatus {
    accepted,
    invalidInput,
    queueFull,
    terminal,
    busy,
    workLimit
};

struct MissionStep {
    MissionOutcome outcome;
    DecisionStatus status;
    MissionStateId state;
    std::optional<MissionEventId> event;
    // Declaration index in the immutable definition, even for a suspended guard.
    std::optional<std::size_t> transition;
    DecisionStatistics statistics;
    // Declaration index of an internal timer, absent for an external event.
    std::optional<std::size_t> timer;
    std::size_t submachineDepth{};
};

struct MissionFactReading {
    DecisionStatus status;
    std::optional<MissionValue> value;
};

struct MissionInstanceStatistics {
    std::size_t queuedEvents, residentBytes, peakBytes;
    std::size_t activeTimers;
    std::optional<MissionTime> nextDeadline;
};

class MissionInstance;

struct MissionObservationView {
    const MissionInstance& instance;
    const MissionEvent& event;
    MissionTime time;
    std::optional<std::size_t> timer;
    std::size_t submachineDepth{};
};

// Read-only, synchronous observation. Neither view nor work context may escape.
// The host supplies a consistent observation snapshot for the entire step.
class MissionObservation {
public:
    virtual ~MissionObservation() = default;
    virtual ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) = 0;
};

// Each instance is confined to one owner thread. Moves and destruction require
// no operation in flight. The resource supplied to open() outlives the instance.
// After a move, only destruction of the source is supported.
class MissionInstance {
public:
    MissionInstance(MissionInstance&&) noexcept = default;
    MissionInstance& operator=(MissionInstance&&) = delete;
    // The active leaf. A terminal child still permits ancestor transitions.
    [[nodiscard]] MissionStateId state() const noexcept;
    [[nodiscard]] bool terminal() const noexcept;
    [[nodiscard]] std::uint64_t revision() const noexcept;
    [[nodiscard]] MissionInstanceStatistics statistics() const noexcept;
    [[nodiscard]] MissionPostStatus post(MissionEvent, WorkBudget&) noexcept;
    [[nodiscard]] MissionFactReading fact(MissionFactId, WorkBudget&) const noexcept;
    [[nodiscard]] DecisionStatus setFact(MissionFactWrite, WorkBudget&) noexcept;
    [[nodiscard]] MissionActionPoll nextAction(WorkBudget&) noexcept;
    [[nodiscard]] MissionActionPhase actionPhase() const noexcept;
    [[nodiscard]] bool hasOutstandingAction() const noexcept;
    [[nodiscard]] DecisionStatus receiveAction(const MissionActionReceipt&, WorkBudget&) noexcept;
    [[nodiscard]] DecisionStatus cancelAction(WorkBudget&) noexcept;
    [[nodiscard]] DecisionStatus resumeAction(WorkBudget&) noexcept;
    // At most one due timer or external event. A blocked step preserves the
    // selected input and memory. Completions, due timers, then the external
    // FIFO are considered in that order across the active scope path.
    // Time is nonnegative and monotone across successful calls. A terminal
    // instance closes input and preserves any remaining queued event count.
    [[nodiscard]] MissionStep advance(MissionTime, MissionObservation&, WorkContext&) noexcept;

private:
    friend class StateMachine;
    explicit MissionInstance(std::shared_ptr<mission_detail::InstanceStorage>) noexcept;
    std::shared_ptr<mission_detail::InstanceStorage> data_;
};

struct MissionOpen {
    DecisionStatus status;
    std::optional<MissionInstance> instance;
};

// Shared immutable structure. The definition's build resource outlives all
// copies and their instances. Quota controllers use their respective upstream.
class StateMachine {
public:
    [[nodiscard]] MissionOpen open(MissionInstanceLimits,
                                   WorkContext&,
                                   MissionTime start = {},
                                   std::optional<std::uint64_t> actionOwner = {}) const noexcept;
    [[nodiscard]] std::uint64_t revision() const noexcept;

private:
    friend class StateMachineBuilder;
    friend class RobotBuilder;
    explicit StateMachine(std::shared_ptr<const mission_detail::MachineStorage>) noexcept;
    std::shared_ptr<const mission_detail::MachineStorage> data_;
};

struct StateMachineBuild {
    DecisionStatus status;
    std::optional<StateMachine> machine;
};

class StateMachineBuilder {
public:
    StateMachineBuilder(std::uint64_t revision, StateMachineLimits, WorkContext&);
    StateMachineBuilder(const StateMachineBuilder&) = delete;
    StateMachineBuilder& operator=(const StateMachineBuilder&) = delete;
    StateMachineBuilder& initial(MissionStateId) noexcept;
    StateMachineBuilder& state(MissionStateId, bool terminal = false) noexcept;
    StateMachineBuilder&
    child(MissionStateId parent, MissionStateId, bool terminal = false) noexcept;
    StateMachineBuilder& compound(MissionStateId,
                                  MissionStateId initialChild,
                                  MissionHistory = MissionHistory::none,
                                  std::optional<MissionStateId> parent = {}) noexcept;
    StateMachineBuilder& event(MissionEventId, MissionValueKind) noexcept;
    StateMachineBuilder& after(MissionStateId owner, MissionEventId, MissionTime delay) noexcept;
    StateMachineBuilder& mount(const MissionSubmachine&) noexcept;
    StateMachineBuilder&
    fact(MissionFactId, MissionValueKind, std::optional<MissionValue> initial = {}) noexcept;
    StateMachineBuilder& transition(MissionTransition,
                                    std::span<const MissionFactWrite> writes = {}) noexcept;
    StateMachineBuilder& act(MissionTransition,
                             const MissionActionBinding&,
                             std::span<const MissionFactWrite> writes = {}) noexcept;
    // Allows callers to skip preparing input after a refusal or build.
    [[nodiscard]] bool acceptingDeclarations() const noexcept {
        return status_ == DecisionStatus::ready && !busy_ && !sealed_;
    }
    [[nodiscard]] StateMachineBuild build() noexcept;

private:
    StateMachineBuilder& declareTransition(MissionTransition,
                                           std::span<const MissionFactWrite>,
                                           const MissionActionBinding*) noexcept;
    StateMachineBuilder& declareState(MissionStateId,
                                      bool,
                                      std::optional<MissionStateId> parent,
                                      std::optional<MissionStateId> initialChild,
                                      MissionHistory) noexcept;
    bool enter() noexcept;
    bool reserve(std::size_t size, std::size_t limit, std::size_t count = 1) noexcept;
    StateMachineLimits limits_;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::shared_ptr<mission_detail::MachineStorage> data_;
    std::optional<MissionStateId> initial_;
    std::size_t ports_{};
    std::size_t actionOutputs_{};
    DecisionStatus status_{DecisionStatus::ready};
    bool busy_{}, sealed_{};
};
}
