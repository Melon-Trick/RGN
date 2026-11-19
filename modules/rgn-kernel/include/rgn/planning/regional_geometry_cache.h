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

struct RegionalGeometryAcquisition {
    SearchSourceStatus status;
    RegionalGeometryLease geometry;
    bool reused{};
};

struct RegionalGeometryResidence {
    std::size_t residentBytes{}, peakBytes{};
};

// Single owner thread, including lease release. The shared quota belongs to
// this cache and its leases. Its upstream outlives all of them. A lease may
// outlive the cache itself. The owner's configuration and upstream allocator
// metadata are outside the charged bytes.
class RegionalGeometryCache final {
public:
    RegionalGeometryCache(std::shared_ptr<QuotaResource>, std::size_t maximumEntries);
    RegionalGeometryCache(const RegionalGeometryCache&) = delete;
    RegionalGeometryCache& operator=(const RegionalGeometryCache&) = delete;

    [[nodiscard]] RegionalGeometryAcquisition acquire(const RegionalGeometryKey&,
                                                      RegionalGeometryReservation,
                                                      RegionalGeometryBuilder&,
                                                      WorkBudget&);
    [[nodiscard]] RegionalGeometryResidence residence() const noexcept;

private:
    struct Entry;
    static RegionalGeometryLease lease(const std::shared_ptr<Entry>&) noexcept;
    void evict(Entry&) noexcept;

    std::shared_ptr<QuotaResource> memory_;
    std::pmr::vector<std::shared_ptr<Entry>> entries_;
    std::size_t nextVictim_{}, externalBytes_{}, peakBytes_{};
    bool busy_{};
};
} // namespace rgn
