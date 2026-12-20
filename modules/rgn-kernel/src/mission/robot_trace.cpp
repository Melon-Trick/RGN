// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/robot_trace.h>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>

namespace rgn {
namespace {
using Status = RobotTraceStatus;
using Bytes = std::span<const std::byte>;
constexpr std::uint64_t magic = 0x45434152544e4752ULL; // RGNTRACE
constexpr std::uint64_t version = 1;
enum class Record : std::uint8_t {
    tick = 1,
    receipt,
    end,
    missing
};
static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);

// The same field walk writes and verifies output. Compare in place to avoid
// storing a second command or reconstructing executable data from the trace.
// O(1) scratch. O(1) per fixed record plus O(n) to copy n host bytes once.
enum class Mode {
    write,
    read,
    compare
};
template <Mode mode>
struct Stream {
    using Range = std::conditional_t<mode == Mode::write, std::span<std::byte>, Bytes>;
    Range data;
    Status status{Status::ready};
    Status mismatch{Status::invalid};

    void fail(Status why) noexcept {
        if (status == Status::ready)
            status = why;
    }
    void transfer(auto& value) noexcept {
        if (status != Status::ready)
            return;
        if (data.size() < sizeof(value)) {
            fail(mode == Mode::write ? Status::byteLimit : Status::missingData);
            return;
        }
        if constexpr (mode == Mode::write)
            std::memcpy(data.data(), &value, sizeof(value));
        else if constexpr (mode == Mode::read)
            std::memcpy(&value, data.data(), sizeof(value));
        else if (std::memcmp(&value, data.data(), sizeof(value)) != 0)
            fail(mismatch);
        data = data.subspan(sizeof(value));
    }
    void word(auto& value) noexcept {
        using T = std::remove_cvref_t<decltype(value)>;
        static_assert(sizeof(T) == 8);
        auto bits = std::bit_cast<std::uint64_t>(value);
        if constexpr (std::endian::native == std::endian::big) {
            for (unsigned shift = 0; shift < 64; shift += 8) {
                auto octet = static_cast<std::uint8_t>(bits >> shift);
                transfer(octet);
                bits = (bits & ~(std::uint64_t{255} << shift)) | (std::uint64_t{octet} << shift);
            }
        } else
            transfer(bits);
        if constexpr (mode == Mode::read)
            value = std::bit_cast<T>(bits);
        if constexpr (std::is_same_v<T, double>)
            if (!std::isfinite(value))
                fail(Status::invalid);
    }
    void bytes(auto& range) noexcept {
        std::uint64_t size = range.size();
        word(size);
        if (status != Status::ready)
            return;
        if (size > data.size()) {
            fail(mode == Mode::write ? Status::byteLimit : Status::missingData);
            return;
        }
        if constexpr (mode == Mode::read)
            range = data.first(size);
        else if (size)
            std::memcpy(data.data(), range.data(), size);
        data = data.subspan(size);
    }
    template <class T>
    void enumeration(auto& value, T last) noexcept {
        auto code = static_cast<std::uint8_t>(value);
        transfer(code);
        if (code > static_cast<std::uint8_t>(last))
            fail(Status::invalid);
        if constexpr (mode == Mode::read)
            value = static_cast<T>(code);
    }
    void flag(bool value) noexcept {
        auto tag = static_cast<std::uint8_t>(value);
        transfer(tag);
    }
    void optional(auto& value, auto visit) noexcept {
        auto tag = static_cast<std::uint8_t>(value.has_value());
        transfer(tag);
        if (tag > 1)
            fail(Status::invalid);
        if (status != Status::ready || !tag)
            return;
        if constexpr (mode == Mode::read)
            value.emplace();
        visit(*value);
    }
    void revision(auto& v) noexcept {
        word(v.identity);
        word(v.revision);
    }
    void permission(auto& v) noexcept {
        optional(v, [&](auto& r) { revision(r); });
    }
    void vector(auto& v) noexcept {
        word(v.x);
        word(v.y);
        word(v.z);
    }
    void state(auto& v) noexcept {
        vector(v.position);
        vector(v.velocity);
        optional(v.support, [&](auto& s) { word(s.value); });
        word(v.hostState);
    }
    void observation(auto& v) noexcept {
        word(v.body.value);
        revision(v.source);
        word(v.version);
        word(v.time);
        state(v.state);
        permission(v.owner);
    }
    void scenario(auto& v) noexcept {
        std::uint64_t marker = magic, format = version;
        word(marker);
        if (marker != magic)
            fail(Status::invalid);
        word(format);
        if (format != version)
            fail(Status::unsupportedVersion);
        revision(v.schema);
        revision(v.profile);
        revision(v.world);
        word(v.body.value);
        word(v.metresPerUnit);
        word(v.secondsPerTimeUnit);
        bytes(v.configuration);
        bytes(v.geometry);
        if (v.metresPerUnit <= 0 || v.secondsPerTimeUnit <= 0 || !v.schema.identity
            || !v.schema.revision)
            fail(Status::invalid);
        if (v.configuration.empty() || v.geometry.empty())
            fail(Status::missingData);
    }
    void tick(auto& v) noexcept {
        std::int64_t now = v.now.count();
        word(now);
        if constexpr (mode == Mode::read)
            v.now = MissionTime{now};
        observation(v.observation);
        word(v.step);
        word(v.availableWork);
        bytes(v.events);
    }
    void receipt(auto& input) noexcept {
        word(input.availableWork);
        auto& v = input.receipt;
        revision(v.execution);
        word(v.sequence);
        enumeration(v.status, ExecutionReceiptStatus::unknown);
        enumeration(v.problem.issue, ExecutionIssue::declined);
        enumeration(v.problem.movement, MovementStatus::phaseLimit);
        enumeration(v.problem.refusal, MovementRefusal::endpoint);
        optional(v.observation, [&](auto& o) { observation(o); });
        permission(v.coordination);
        permission(v.regionalRevision);
        permission(v.regionalContinuation);
        permission(v.steeringBoundary);
    }
    void code(auto value) noexcept {
        auto tag = static_cast<std::uint8_t>(value);
        transfer(tag);
    }
    void problem(NavigationProblem v) noexcept {
        code(v.issue);
        code(v.source);
        code(v.strategy);
        code(v.movement);
        code(v.refusal);
    }
    void command(const MovementCommand& c) noexcept {
        auto execution = c.execution();
        revision(execution);
        auto sequence = c.sequence();
        word(sequence);
        code(c.kind());
        observation(c.before());
        const auto& candidate = c.candidate();
        auto source = candidate.sourceRevision(), model = candidate.modelRevision();
        revision(source);
        revision(model);
        const auto& request = candidate.request();
        state(request.initial);
        state(request.terminal);
        word(request.body.value);
        word(request.duration);
        const auto& program = candidate.program();
        vector(program.initialVelocityChange);
        vector(program.terminalVelocityChange);
        word(program.cost);
        std::int64_t priority = program.priority;
        word(priority);
        code(program.contact);
        word(program.extension);
        auto start = c.begin(), end = c.end();
        word(start);
        word(end);
        flag(c.releasesAtPhaseEnd());
        for (const auto& token : {c.coordination(),
                                  c.regionalRevision(),
                                  c.regionalContinuation(),
                                  c.steeringBoundary()})
            permission(token);
    }
    void decision(const RobotJourneyStep& v, NavigationProblem why) noexcept {
        mismatch = Status::decisionMismatch;
        code(v.status);
        code(v.phase);
        code(v.event);
        problem(why);
        mismatch = Status::commandMismatch;
        optional(v.command, [&](const auto& c) { command(c); });
    }
    void update(const RobotMovementUpdate& v) noexcept {
        mismatch = Status::receiptMismatch;
        code(v.status);
        optional(v.update, [&](const auto& result) {
            code(result.event);
            code(result.report.phase);
            code(result.report.authority);
            code(result.report.problem.issue);
            code(result.report.problem.movement);
            code(result.report.problem.refusal);
        });
    }
    void terminal(const RobotJourney& v) noexcept {
        mismatch = Status::terminalMismatch;
        if (!v.finished() || v.pendingMovement())
            fail(mode == Mode::write ? Status::invalid : mismatch);
        code(v.phase());
        code(v.failure());
        problem(v.problem());
        const auto arrival = v.arrival();
        optional(arrival, [&](const auto& o) { observation(o); });
    }
};

template <class Operation>
Status
append(std::span<std::byte> storage, std::size_t& used, Status& status, Operation write) noexcept {
    if (status != Status::ready)
        return status;
    Stream<Mode::write> s{storage.subspan(used)};
    write(s);
    // Only publish whole records. A short buffer leaves a replayable prefix
    // whose absent end marker prevents it being mistaken for a full capture.
    if (s.status == Status::ready)
        used = storage.size() - s.data.size();
    return status = s.status;
}
}
RobotTraceWriter::RobotTraceWriter(std::span<std::byte> storage,
                                   const RobotTraceScenario& v) noexcept
    : storage_(storage) {
    append(storage_, used_, status_, [&](auto& s) { s.scenario(v); });
}
RobotTraceStatus RobotTraceWriter::tick(const RobotTraceTick& input,
                                        const RobotJourneyStep& step,
                                        NavigationProblem problem) noexcept {
    return append(storage_, used_, status_, [&](auto& s) {
        s.code(Record::tick);
        s.tick(input);
        s.decision(step, problem);
    });
}
RobotTraceStatus RobotTraceWriter::receipt(const RobotTraceReceipt& input,
                                           const RobotMovementUpdate& result) noexcept {
    return append(storage_, used_, status_, [&](auto& s) {
        s.code(Record::receipt);
        s.receipt(input);
        s.update(result);
    });
}
RobotTraceStatus RobotTraceWriter::finish(const RobotJourney& v) noexcept {
    if (append(storage_,
               used_,
               status_,
               [&](auto& s) {
                   s.code(Record::end);
                   s.terminal(v);
               })
        == Status::ready)
        status_ = Status::complete;
    return status_;
}
void RobotTraceWriter::missing() noexcept {
    if (append(storage_, used_, status_, [](auto& s) { s.code(Record::missing); }) == Status::ready)
        status_ = Status::missingData;
}

RobotReplay::RobotReplay(Bytes bytes, std::size_t maximumBytes) noexcept : remaining_(bytes) {
    if (bytes.size() > maximumBytes) {
        status_ = Status::byteLimit;
        return;
    }
    Stream<Mode::read> s{bytes};
    RobotTraceScenario value{};
    s.scenario(value);
    status_ = s.status;
    if (status_ == Status::ready) {
        scenario_ = value;
        remaining_ = s.data;
    }
}

bool RobotReplay::expect(Awaiting phase) noexcept {
    if (status_ != Status::ready)
        return false;
    if (awaiting_ == phase)
        return true;
    status_ = Status::invalid;
    return false;
}
std::optional<RobotReplayInput> RobotReplay::next() noexcept {
    if (!expect(Awaiting::input))
        return {};
    ++record_;
    Stream<Mode::read> s{remaining_};
    Record kind{};
    s.enumeration(kind, Record::missing);
    RobotReplayInput result;
    switch (kind) {
        case Record::tick: {
            auto& tick = result.emplace<RobotTraceTick>();
            s.tick(tick);
            awaiting_ = Awaiting::decision;
            break;
        }
        case Record::receipt: {
            auto& input = result.emplace<RobotTraceReceipt>();
            s.receipt(input);
            const auto& receipt = input.receipt;
            if (!pending_ || *pending_ != receipt.sequence || execution_ != receipt.execution)
                s.fail(Status::receiptMismatch);
            unresolved_ = receipt.status == ExecutionReceiptStatus::unknown;
            awaiting_ = Awaiting::receipt;
            break;
        }
        case Record::end:
            if (pending_)
                s.fail(Status::missingData);
            result.emplace<RobotTraceEnd>();
            awaiting_ = Awaiting::end;
            break;
        case Record::missing:
            s.fail(Status::missingData);
            break;
        default:
            s.fail(Status::invalid);
            break;
    }
    status_ = s.status;
    if (status_ != Status::ready)
        return {};
    remaining_ = s.data;
    return result;
}

RobotTraceStatus RobotReplay::verify(const RobotJourneyStep& step,
                                     NavigationProblem problem) noexcept {
    if (!expect(Awaiting::decision))
        return status_;
    Stream<Mode::compare> s{remaining_};
    s.decision(step, problem);
    if (step.command) {
        if (pending_)
            s.fail(Status::receiptMismatch);
        pending_ = step.command->sequence();
        execution_ = step.command->execution();
    }
    remaining_ = s.data;
    awaiting_ = Awaiting::input;
    return status_ = s.status;
}

RobotTraceStatus RobotReplay::verify(const RobotMovementUpdate& result) noexcept {
    if (!expect(Awaiting::receipt))
        return status_;
    Stream<Mode::compare> s{remaining_};
    s.update(result);
    if (!unresolved_ && result.status == DecisionStatus::ready)
        pending_.reset();
    remaining_ = s.data;
    awaiting_ = Awaiting::input;
    return status_ = s.status;
}

RobotTraceStatus RobotReplay::verify(const RobotJourney& journey) noexcept {
    if (!expect(Awaiting::end))
        return status_;
    Stream<Mode::compare> s{remaining_};
    s.terminal(journey);
    if (!s.data.empty())
        s.fail(Status::invalid);
    return status_ = s.status == Status::ready ? Status::complete : s.status;
}
}
