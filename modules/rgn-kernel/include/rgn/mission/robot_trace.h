// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/robot.h>
#include <span>
#include <variant>

namespace rgn {
// The host schema identifies the decoders for both byte ranges and per-tick
// events. Include resolved settings, model inputs and topology, never handles.
// All ranges borrow their backing storage. Mission timestamps use nanoseconds.
struct RobotTraceScenario {
    SourceRevision schema, profile, world;
    MovementBody body;
    double metresPerUnit, secondsPerTimeUnit;
    std::span<const std::byte> configuration, geometry;
};

struct RobotTraceTick {
    MissionTime now;
    MovementObservation observation;
    double step;
    std::uint64_t availableWork;
    std::span<const std::byte> events{};
};

struct RobotTraceReceipt {
    ExecutionReceipt receipt;
    std::uint64_t availableWork;
};

enum class RobotTraceStatus {
    ready,
    complete,
    byteLimit,
    missingData,
    invalid,
    unsupportedVersion,
    decisionMismatch,
    commandMismatch,
    receiptMismatch,
    terminalMismatch
};

// Explicit observation only. A capture failure must never prevent actuation,
// reconciliation or settlement. Use a distinct caller-owned span per journey.
class RobotTraceWriter {
public:
    RobotTraceWriter(std::span<std::byte>, const RobotTraceScenario&) noexcept;
    RobotTraceWriter(const RobotTraceWriter&) = delete;
    RobotTraceWriter& operator=(const RobotTraceWriter&) = delete;
    // Manual delivery only. Record before submitting the effect. For automatic
    // delivery pass this writer directly to RobotJourney::tick instead.
    RobotTraceStatus
    tick(const RobotTraceTick&, const RobotJourneyStep&, NavigationProblem) noexcept;
    RobotTraceStatus receipt(const RobotTraceReceipt&, const RobotMovementUpdate&) noexcept;
    RobotTraceStatus finish(const RobotJourney&) noexcept;
    // Call when a host input cannot be captured. The prefix is not a complete run.
    void missing() noexcept;
    RobotTraceStatus status() const noexcept {
        return status_;
    }
    std::span<const std::byte> bytes() const noexcept {
        return storage_.first(used_);
    }

private:
    std::span<std::byte> storage_;
    std::size_t used_{};
    RobotTraceStatus status_{RobotTraceStatus::ready};
};

struct RobotTraceEnd {};
using RobotReplayInput = std::variant<RobotTraceTick, RobotTraceReceipt, RobotTraceEnd>;

// Borrow immutable bytes for the entire replay. Construct a fresh isolated
// journey from scenario(). Feed next() to that journey, never a real target.
// Verify each result before requesting the next input. Divergence is terminal.
class RobotReplay {
public:
    RobotReplay(std::span<const std::byte>, std::size_t maximumBytes) noexcept;
    const RobotTraceScenario& scenario() const noexcept {
        return scenario_;
    }
    RobotTraceStatus status() const noexcept {
        return status_;
    }
    std::size_t record() const noexcept {
        return record_;
    }
    std::optional<RobotReplayInput> next() noexcept;
    RobotTraceStatus verify(const RobotJourneyStep&, NavigationProblem) noexcept;
    RobotTraceStatus verify(const RobotMovementUpdate&) noexcept;
    RobotTraceStatus verify(const RobotJourney&) noexcept;

private:
    enum class Awaiting {
        input,
        decision,
        receipt,
        end
    };
    bool expect(Awaiting) noexcept;
    std::span<const std::byte> remaining_;
    RobotTraceScenario scenario_{};
    std::size_t record_{};
    Awaiting awaiting_{Awaiting::input};
    RobotTraceStatus status_{RobotTraceStatus::ready};
    SourceRevision execution_{};
    std::optional<std::uint64_t> pending_;
    bool unresolved_{};
};
}
