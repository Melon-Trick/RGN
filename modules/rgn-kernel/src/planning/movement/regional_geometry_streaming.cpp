// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_geometry_streaming.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace rgn {
namespace {
using Status = SearchSourceStatus;

struct LeaveFrame {
    bool& busy;
    ~LeaveFrame() {
        busy = false;
    }
};
} // namespace

std::optional<RegionalStreamingDemand> RegionalStreamingHorizon::predict() const noexcept {
    using Reason = RegionalDemandReason;
    if (!std::isfinite(remainingDistance) || remainingDistance < 0 || !std::isfinite(speed)
        || speed < 0 || !std::isfinite(guaranteedDeceleration) || guaranteedDeceleration <= 0
        || !std::isfinite(responseTime) || responseTime < 0 || !std::isfinite(preparationTime)
        || preparationTime < 0)
        return std::nullopt;
    if (remainingDistance == 0)
        return RegionalStreamingDemand{Reason::brakingReserve, 0.};
    if (speed == 0)
        return RegionalStreamingDemand{Reason::prefetch, std::nullopt};

    // O(1) time and storage per observation. Solve d = v*(t + response)
    // + v²/(2*a) for t. Dividing first avoids squaring a large speed.
    const auto useful =
        remainingDistance / speed - responseTime - (speed / guaranteedDeceleration) * .5;
    if (!std::isfinite(useful))
        return std::nullopt;
    if (useful <= 0)
        return RegionalStreamingDemand{Reason::brakingReserve, 0.};
    return RegionalStreamingDemand{
        useful <= preparationTime ? Reason::preparationDue : Reason::prefetch, useful};
}

RegionalStreamingObservation
RegionalStreamingDemand::observe(std::span<const RegionalGeometryKey> corridor) const noexcept {
    // O(1) time and space. Promote only the first key and borrow the tail
    // so the normal lookahead limit and cross-agent coalescing still apply.
    if (corridor.empty() || reason == RegionalDemandReason::prefetch)
        return {std::nullopt, corridor};
    return {corridor.front(), corridor.subspan(1)};
}

RegionalGeometryStreaming::RegionalGeometryStreaming(
    RegionalGeometryCache& cache,
    RegionalGeometryExecutor& executor,
    std::shared_ptr<RegionalGeometryBuilder> builder,
    RegionalStreamingLimits limits,
    std::pmr::memory_resource& control)
    : cache_(cache), executor_(executor), builder_(std::move(builder)), limits_(limits),
      requests_(&control), flights_(&control) {
    if (!builder_)
        throw std::invalid_argument("Regional streaming requires a worker-safe builder");
    if (limits_.minimumStableFrames != 0 && !cache_.revisions_)
        throw std::invalid_argument("Regional edit coalescing requires a revision view");
    requests_.reserve(limits_.maximumRequests);
    flights_.reserve(limits_.maximumInFlight);
}

RegionalGeometryStreaming::~RegionalGeometryStreaming() {
    close();
}

bool RegionalGeometryStreaming::add(const RegionalGeometryKey& key,
                                    bool urgent,
                                    std::uint64_t frameNumber,
                                    RegionalStreamingFrame& frame,
                                    WorkBudget& work) noexcept {
    if (!work.consume(1))
        return false;
    const auto freshness = cache_.inspect(key, work);
    if (freshness.status == Status::stale) {
        ++frame.stale;
        return true;
    }
    if (freshness.status == Status::missingData) {
        ++frame.unavailable;
        return true;
    }
    if (freshness.status != Status::ready
        || (freshness.changedFrame && *freshness.changedFrame > frameNumber)) {
        frame.status = freshness.status == Status::ready ? Status::invalid : freshness.status;
        frame.refusedKey = key;
        return false;
    }
    // O(1) time and space per key, excluding the host lookup. The latest
    // timestamp replaces any prior candidate without retaining edit history.
    if (freshness.changedFrame
        && frameNumber - *freshness.changedFrame < limits_.minimumStableFrames) {
        ++frame.stabilizing;
        return true;
    }
    // R queued and F in flight: O(R + F) checked against the frame grant,
    // O(1) scratch and append. Refresh interest even for a truncated queue.
    if (!work.consume(requests_.size()) || !work.consume(flights_.size()))
        return false;
    const auto flight = std::ranges::find(flights_, key, &Flight::key);
    if (flight != flights_.end())
        flight->observed = true;
    if (std::ranges::find(requests_, key, &Request::key) != requests_.end()) {
        ++frame.coalesced;
    } else if (requests_.size() == limits_.maximumRequests) {
        frame.requestLimit = true;
    } else {
        requests_.push_back({key, urgent});
    }
    return true;
}

bool RegionalGeometryStreaming::collect(std::span<const RegionalStreamingObservation> observations,
                                        std::uint64_t frameNumber,
                                        RegionalStreamingFrame& frame,
                                        WorkBudget& work) noexcept {
    requests_.clear();
    if (!work.consume(flights_.size()))
        return false;
    for (auto& flight : flights_)
        flight.observed = false;
    for (const auto& observation : observations) {
        if (!work.consume(1)
            || (observation.awaited && !add(*observation.awaited, true, frameNumber, frame, work)))
            return false;
    }
    for (const auto& observation : observations) {
        if (!work.consume(1))
            return false;
        const auto corridor = observation.corridor.first(
            std::min(observation.corridor.size(), limits_.corridorLookahead));
        for (const auto& key : corridor) {
            if (!add(key, false, frameNumber, frame, work))
                return false;
        }
    }
    frame.requests = requests_.size();
    return true;
}

void RegionalGeometryStreaming::publish(std::size_t maximum,
                                        RegionalStreamingFrame& frame,
                                        WorkBudget& work) noexcept {
    for (std::size_t index = 0; index < maximum && !flights_.empty(); ++index) {
        // F in-flight slots: charge O(F) to match an out-of-order completion
        // before taking ownership. Unordered removal uses O(1) extra space.
        if (!work.consume(1) || !work.consume(flights_.size()))
            return;
        auto task = executor_.poll();
        if (!task)
            return;
        const auto key = task->key();
        const auto flight = std::ranges::find(flights_, task->ticket(), &Flight::ticket);
        if (flight == flights_.end() || flight->key != key) {
            frame.status = Status::invalid;
            frame.refusedKey = key;
            return;
        }
        const auto cancelled = flight->cancelled;
        *flight = flights_.back();
        flights_.pop_back();
        const auto status = cache_.complete(std::move(task), !cancelled);
        if (cancelled) {
            ++frame.discarded;
        } else if (status == Status::ready) {
            ++frame.published;
        } else {
            frame.status = status;
            frame.refusedKey = key;
            return;
        }
    }
}

void RegionalGeometryStreaming::submit(std::size_t maximum,
                                       RegionalStreamingFrame& frame,
                                       WorkBudget& work) noexcept {
    for (auto& request : requests_) {
        if (frame.submitted == maximum)
            return;
        if (!work.consume(1))
            return;
        if (flights_.size() == limits_.maximumInFlight) {
            frame.inFlightLimit = true;
            return;
        }
        auto submission = cache_.reserve(request.key,
                                         limits_.reservation,
                                         limits_.maximumConstructionWork,
                                         builder_,
                                         request.urgent,
                                         work);
        if (submission.status == Status::missingData)
            continue;
        if (submission.status == Status::ready && !submission.task) {
            if (request.urgent)
                request.pin = std::move(submission.resident);
            ++frame.resident;
            continue;
        }
        if (submission.status == Status::memoryLimit && !request.urgent) {
            frame.prefetchPressure = true;
            return;
        }
        if (submission.status != Status::ready) {
            frame.status = submission.status;
            frame.refusedKey = request.key;
            return;
        }
        const auto ticket = submission.task->ticket();
        if (auto rejected = executor_.submit(std::move(submission.task))) {
            static_cast<void>(cache_.complete(std::move(rejected), false));
            frame.executorBusy = true;
            return;
        }
        flights_.push_back({request.key, ticket});
        ++frame.submitted;
    }
}

RegionalStreamingFrame
RegionalGeometryStreaming::advance(std::span<const RegionalStreamingObservation> observations,
                                   RegionalStreamingFrameLimits limits,
                                   WorkBudget& work) noexcept {
    RegionalStreamingFrame frame;
    if (busy_ || closed_ || limits.frameNumber < lastFrame_) {
        frame.status = Status::invalid;
        return frame;
    }
    busy_ = true;
    const LeaveFrame leave{busy_};
    lastFrame_ = limits.frameNumber;
    frame.inFlight = flights_.size();
    if (!collect(observations, limits.frameNumber, frame, work)) {
        if (work.exhausted())
            frame.status = Status::workLimit;
        return frame;
    }
    // Commit withdrawals only after a complete scan. Updating F flights
    // is O(F) work and O(1) scratch; cancellation is sticky for each ticket.
    if (!work.consume(flights_.size())) {
        frame.status = Status::workLimit;
        return frame;
    }
    for (auto& flight : flights_)
        flight.cancelled |= !flight.observed;
    publish(limits.maximumCompletions, frame, work);
    if (frame.status == Status::ready && !work.exhausted())
        submit(limits.maximumSubmissions, frame, work);
    requests_.clear();
    if (work.exhausted())
        frame.status = Status::workLimit;
    frame.inFlight = flights_.size();
    return frame;
}

void RegionalGeometryStreaming::close() noexcept {
    if (closed_ || busy_)
        return;
    closed_ = true;
    executor_.stop();
    for (const auto& flight : flights_)
        cache_.abandon(flight.ticket);
    flights_.clear();
}
} // namespace rgn
