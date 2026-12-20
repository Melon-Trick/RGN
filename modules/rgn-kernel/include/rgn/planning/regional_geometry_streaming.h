// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/regional_geometry_cache.h>
#include <span>

namespace rgn {
// Dedicated to one stream. Submit and poll are nonblocking, with no
// callbacks into the owner. Submit accepts ownership or returns the original
// job untouched. Poll returns each completed job at most once, after run()
// and synchronization with the worker. Stop synchronizes with all workers
// and destroys any jobs the owner has yet to receive. Call stop outside a frame.
class RegionalGeometryExecutor {
public:
    virtual ~RegionalGeometryExecutor() = default;
    virtual std::unique_ptr<RegionalGeometryTask>
        submit(std::unique_ptr<RegionalGeometryTask>) noexcept = 0;
    virtual std::unique_ptr<RegionalGeometryTask> poll() noexcept = 0;
    virtual void stop() noexcept = 0;
};

struct RegionalStreamingLimits {
    std::size_t maximumRequests, maximumInFlight, corridorLookahead;
    RegionalGeometryReservation reservation;
    std::uint64_t maximumConstructionWork;
    // Coalesce repeated edits until the latest revision has been stable
    // for this many owner frames. A guarded cache supplies the last change.
    std::uint64_t minimumStableFrames{};
};

struct RegionalStreamingFrameLimits {
    std::size_t maximumSubmissions, maximumCompletions;
    std::uint64_t frameNumber{};
};

struct RegionalStreamingObservation {
    std::optional<RegionalGeometryKey> awaited;
    // Ordered in direction of travel, starting at the next region to prepare.
    std::span<const RegionalGeometryKey> corridor;
};

enum class RegionalDemandReason {
    prefetch,
    preparationDue,
    brakingReserve
};

struct RegionalStreamingDemand {
    RegionalDemandReason reason;
    // Seconds until the successor needs to be usable. No finite deadline
    // when stationary away from the limit. Zero means no reserve to spare.
    std::optional<double> usefulTime;

    // Borrows the corridor until advance(). Supply an already blocking key
    // directly as awaited instead of making it depend on a forecast.
    [[nodiscard]] RegionalStreamingObservation
    observe(std::span<const RegionalGeometryKey> corridor) const noexcept;
};

struct RegionalStreamingHorizon {
    // Distance along the validated path to its usable limit. Use a speed
    // bound if the observed speed could increase before braking begins.
    double remainingDistance, speed, guaranteedDeceleration;
    // Include observation cadence and actuation lag in the response time.
    double responseTime, preparationTime;

    // Scheduling only. Never substitutes for an interruption permit or
    // collision proof. Reject invalid or unrepresentable measurements.
    [[nodiscard]] std::optional<RegionalStreamingDemand> predict() const noexcept;
};

struct RegionalStreamingFrame {
    SearchSourceStatus status{SearchSourceStatus::ready};
    std::optional<RegionalGeometryKey> refusedKey;
    std::size_t requests{}, coalesced{}, resident{}, inFlight{};
    std::size_t submitted{}, published{}, discarded{};
    std::size_t stale{}, unavailable{}, stabilizing{};
    bool requestLimit{}, inFlightLimit{}, executorBusy{}, prefetchPressure{};
};

// Single-owner adapter. Cache, executor and control resource outlive it.
// A worker-safe builder owns or shares the snapshots needed by build().
// A complete frame of observations replaces queued demand. Include an
// awaited key until its consumer has acquired the resident detail.
class RegionalGeometryStreaming final {
public:
    RegionalGeometryStreaming(RegionalGeometryCache&,
                              RegionalGeometryExecutor&,
                              std::shared_ptr<RegionalGeometryBuilder>,
                              RegionalStreamingLimits,
                              std::pmr::memory_resource&);
    RegionalGeometryStreaming(const RegionalGeometryStreaming&) = delete;
    RegionalGeometryStreaming& operator=(const RegionalGeometryStreaming&) = delete;
    ~RegionalGeometryStreaming();

    [[nodiscard]] RegionalStreamingFrame advance(std::span<const RegionalStreamingObservation>,
                                                 RegionalStreamingFrameLimits,
                                                 WorkBudget&) noexcept;
    // Potentially waits for the executor. Idempotent, outside a frame.
    void close() noexcept;

private:
    struct Request {
        RegionalGeometryKey key;
        bool urgent;
        RegionalGeometryLease pin{};
    };
    struct Flight {
        RegionalGeometryKey key;
        std::uint64_t ticket;
        bool cancelled{}, observed{};
    };

    bool collect(std::span<const RegionalStreamingObservation>,
                 std::uint64_t frameNumber,
                 RegionalStreamingFrame&,
                 WorkBudget&) noexcept;
    bool add(const RegionalGeometryKey&,
             bool urgent,
             std::uint64_t frameNumber,
             RegionalStreamingFrame&,
             WorkBudget&) noexcept;
    void publish(std::size_t, RegionalStreamingFrame&, WorkBudget&) noexcept;
    void submit(std::size_t, RegionalStreamingFrame&, WorkBudget&) noexcept;

    RegionalGeometryCache& cache_;
    RegionalGeometryExecutor& executor_;
    std::shared_ptr<RegionalGeometryBuilder> builder_;
    RegionalStreamingLimits limits_;
    std::pmr::vector<Request> requests_;
    std::pmr::vector<Flight> flights_;
    std::uint64_t lastFrame_{};
    bool busy_{}, closed_{};
};
} // namespace rgn
