// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/domain.h>
#include <rgn/planning/regional_geometry.h>
#include <rgn/support/quota_resource.h>
#include <variant>
#include <vector>

namespace rgn {
struct RegionalGeometryKey {
    SourceRevision world, region, construction;
    NavigationSourceDomain domain;
    friend bool operator==(const RegionalGeometryKey&, const RegionalGeometryKey&) = default;
};

struct RegionalGeometryFreshness {
    SearchSourceStatus status;
    // In the same frame sequence as the streaming owner. Empty means the
    // exact key is already stable, for example for an immutable baseline.
    std::optional<std::uint64_t> changedFrame{};
};

// Authoritative owner-thread view of the exact world, region and construction
// revisions. Reply stale for retired keys and missingData for unknown coverage.
// Keep it stable during each advance/acquisition and charge query work to the
// supplied grant. Never reenter the cache or stream from inspect().
class RegionalGeometryRevisionView {
public:
    virtual ~RegionalGeometryRevisionView() = default;
    virtual RegionalGeometryFreshness inspect(const RegionalGeometryKey&, WorkBudget&) noexcept = 0;
};

struct RegionalGeometryReservation {
    // Includes scratch and retained allocations. External bytes are a bound
    // on descriptors/allocations outside the resource and remain charged to
    // the entry until eviction. The producer must enforce both bounds.
    std::size_t maximumResourceBytes, maximumExternalBytes;
};

using RegionalGeometryData =
    std::variant<std::monostate, std::unique_ptr<GroundMesh>, std::unique_ptr<Volume>>;

// Copies keep the slot pinned. Geometry pointers are borrowed for the
// lease's lifetime. The slot's reusable ownership block stays private.
class RegionalGeometryLease final {
public:
    RegionalGeometryLease() noexcept = default;
    [[nodiscard]] const GroundMesh* ground() const noexcept;
    [[nodiscard]] const Volume* volume() const noexcept;

private:
    friend class RegionalGeometryCache;
    explicit RegionalGeometryLease(std::shared_ptr<const GroundMesh> mesh) noexcept
        : geometry_(std::move(mesh)) {}
    explicit RegionalGeometryLease(std::shared_ptr<const Volume> volume) noexcept
        : geometry_(std::move(volume)) {}

    std::variant<std::monostate, std::shared_ptr<const GroundMesh>, std::shared_ptr<const Volume>>
        geometry_;
};

struct RegionalGeometryProduct {
    SearchSourceStatus status;
    RegionalGeometryData geometry;
};

class RegionalGeometryBuilder {
public:
    virtual ~RegionalGeometryBuilder() = default;
    // Borrowed for a single construction. All resource-backed geometry must
    // use the supplied resource. The construction revision covers every
    // parameter that influences geometry, including effective clearance.
    virtual RegionalGeometryProduct build(const RegionalGeometryKey&,
                                          RegionalGeometryReservation,
                                          WorkBudget&,
                                          std::pmr::memory_resource&) = 0;
};

// Exclusive transfer to a worker and back. The worker owns the quota and
// geometry until the executor returns the task to the owner's thread.
class RegionalGeometryTask final {
public:
    RegionalGeometryTask(const RegionalGeometryTask&) = delete;
    RegionalGeometryTask& operator=(const RegionalGeometryTask&) = delete;
    [[nodiscard]] const RegionalGeometryKey& key() const noexcept {
        return key_;
    }
    [[nodiscard]] std::uint64_t ticket() const noexcept {
        return ticket_;
    }
    void run() noexcept;

private:
    friend class RegionalGeometryCache;
    RegionalGeometryTask(RegionalGeometryKey,
                         RegionalGeometryReservation,
                         std::size_t,
                         std::uint64_t,
                         std::uint64_t,
                         std::shared_ptr<RegionalGeometryBuilder>);

    RegionalGeometryKey key_;
    RegionalGeometryReservation reservation_;
    std::size_t slot_;
    std::uint64_t ticket_;
    std::shared_ptr<RegionalGeometryBuilder> builder_;
    WorkBudget work_;
    QuotaResource memory_;
    RegionalGeometryProduct product_{SearchSourceStatus::invalid, {}};
    bool finished_{};
};

struct RegionalGeometryAcquisition {
    SearchSourceStatus status;
    RegionalGeometryLease geometry;
    bool reused{};
};

struct RegionalGeometryResidence {
    std::size_t residentBytes{}, peakBytes{}, reservedBytes{};
};

// Single owner thread, including lease release. The shared quota belongs to
// this cache and its leases. Its upstream outlives all of them. A lease may
// outlive the cache itself. The owner's configuration and upstream allocator
// metadata are outside the charged bytes.
class RegionalGeometryCache final {
public:
    RegionalGeometryCache(std::shared_ptr<QuotaResource>, std::size_t maximumEntries);
    // The guarded form borrows the latest revision view for the cache's lifetime.
    RegionalGeometryCache(std::shared_ptr<QuotaResource>,
                          std::size_t maximumEntries,
                          RegionalGeometryRevisionView&);
    RegionalGeometryCache(const RegionalGeometryCache&) = delete;
    RegionalGeometryCache& operator=(const RegionalGeometryCache&) = delete;

    [[nodiscard]] RegionalGeometryAcquisition acquire(const RegionalGeometryKey&,
                                                      RegionalGeometryReservation,
                                                      RegionalGeometryBuilder&,
                                                      WorkBudget&);
    [[nodiscard]] RegionalGeometryAcquisition lookup(const RegionalGeometryKey&, WorkBudget&);
    [[nodiscard]] RegionalGeometryResidence residence() const noexcept;

private:
    friend class RegionalGeometryStreaming;
    struct Entry;
    struct Selection {
        SearchSourceStatus status;
        std::optional<std::size_t> index;
        std::optional<std::size_t> vacant;
        bool buildable{};
    };
    struct Submission {
        SearchSourceStatus status;
        std::unique_ptr<RegionalGeometryTask> task;
        RegionalGeometryLease resident{};
    };
    [[nodiscard]] RegionalGeometryFreshness inspect(const RegionalGeometryKey&,
                                                    WorkBudget&) const noexcept;
    [[nodiscard]] Selection select(const RegionalGeometryKey&, WorkBudget&) const noexcept;
    [[nodiscard]] Selection claim(Selection, std::size_t, bool, WorkBudget&) noexcept;
    [[nodiscard]] Submission reserve(const RegionalGeometryKey&,
                                     RegionalGeometryReservation,
                                     std::uint64_t,
                                     const std::shared_ptr<RegionalGeometryBuilder>&,
                                     bool,
                                     WorkBudget&);
    [[nodiscard]] SearchSourceStatus complete(std::unique_ptr<RegionalGeometryTask>, bool) noexcept;
    void abandon(std::uint64_t) noexcept;
    static RegionalGeometryLease lease(const std::shared_ptr<Entry>&) noexcept;
    void evict(Entry&) noexcept;

    std::shared_ptr<QuotaResource> memory_;
    std::pmr::vector<std::shared_ptr<Entry>> entries_;
    RegionalGeometryRevisionView* revisions_{};
    std::size_t nextVictim_{}, externalBytes_{}, peakBytes_{}, reservedBytes_{};
    std::uint64_t nextTicket_{};
    bool busy_{};
};
} // namespace rgn
