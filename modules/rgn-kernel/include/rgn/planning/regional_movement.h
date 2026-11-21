// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_sequence.h>
#include <rgn/navigation/domain.h>
#include <rgn/planning/movement_search.h>
#include <rgn/world/ground.h>
#include <rgn/world/rigid_rotation.h>

namespace rgn {
class NavigationBuilder;
class NavigationConfiguration;
class CatalogueMovement;

struct RegionalMovementAnchor {
    SourceRevision region;
    SearchState local;
    friend bool operator==(const RegionalMovementAnchor&, const RegionalMovementAnchor&) = default;
};
struct RegionalMovementPort {
    // Local IDs in the initial and terminal region respectively.
    SearchState departure, arrival;
    std::shared_ptr<const MovementModel> model;
    double duration;
    // A keyed lookup without a profile can report the expected model revision.
    // A physical opening still requires the resolved model object.
    std::optional<SourceRevision> expectedModel{};
};
struct RegionalMovementRequest {
    RegionalMovementAnchor initial, terminal;
    // Empty closes a passage between regions, or selects local refinement
    // when both anchors belong to the same region revision.
    std::optional<RegionalMovementPort> port;
    MovementBody body;
    SourceRevision revision;
};
struct LoadedMovementRegion {
    // Owns the dependencies of the source (e.g. mesh and sampler or sparse
    // volume), either directly or through an aliasing owner. Its revision must
    // equal the requested region identity/version.
    std::shared_ptr<MovementSource> source;
    Aabb bounds; // Domain of the region's selectable anchors in the common frame.
    Vec3 translation{};
    RigidRotation rotation{};
    std::optional<double> maximumRoundTripError{};
    std::optional<double> maximumVelocityRoundTripError{};
    // Empty for sources that do not guarantee a navigation domain.
    std::optional<NavigationSourceDomain> domain{};
};
[[nodiscard]] constexpr bool
allowsRegionalDomain(NavigationRoutingDomains policy,
                     std::optional<NavigationSourceDomain> domain) noexcept {
    return domain ? allowsRoutingDomain(policy, *domain)
                  : policy == NavigationRoutingDomains::groundAndVolume;
}
struct RegionalMovementLoad {
    SearchSourceStatus status;
    std::optional<LoadedMovementRegion> region;
};
// Synchronous, owner-thread region acquisition. Return missingData when data
// are absent and stale when the requested revision cannot be served. Charge
// loading/build work to the supplied cumulative grant and allocate new region
// payload and scratch from the supplied resource. The source can reuse existing
// host-owned immutable data. Do not publish copies that retain this resource.
// Models used in a prepared movement must own their program data or borrow it
// from a separate lifetime that covers execution and any host command copies.
class RegionalMovementProvider {
public:
    virtual ~RegionalMovementProvider() = default;
    virtual RegionalMovementLoad load(SourceRevision, WorkBudget&, std::pmr::memory_resource&) = 0;
    // Use only choices of this resolved profile. A cached source must have
    // been built with the same selection. Supplied generation limits apply.
    virtual RegionalMovementLoad loadSelected(SourceRevision,
                                              const NavigationConfiguration&,
                                              WorkBudget&,
                                              std::pmr::memory_resource&) {
        return {SearchSourceStatus::unsupported, {}};
    }
};

// Port/connector choices use the selected model object and a declared duration.
// The normal movement preparation still validates the endpoints and trajectory.
[[nodiscard]] SearchSourceStatus
checkRegionalMovementDuration(const CatalogueMovement&, double duration, WorkBudget&) noexcept;
[[nodiscard]] SearchSourceStatus checkRegionalMovementSelection(const NavigationConfiguration&,
                                                                const MovementModel&,
                                                                double duration,
                                                                WorkBudget&) noexcept;
struct RegionalMovementEndpoints {
    SearchState initial, terminal; // Composed IDs are local to this window revision.
    MovementSequenceRequest request;
    RegionalMovementAnchor initialAnchor, terminalAnchor;
};
struct RegionalMovementStatistics {
    std::uint64_t work{};
    std::size_t residentBytes{}, peakBytes{}, controlBytes{};
};
struct RegionalMovementBuild;
// Owns one local region or two regions with at most one explicit directed port.
// The common revision covers child views, frame, body and port. Bounds check selected anchors
// only; the physical world still validates whole trajectories. This source
// can be used with NavigationBuilder::source for the common static search.
// The caller retains the window during all borrows. Host caches, fixed control
// and subsequent query/execution quotas are separate from maximumLoadBytes.
class RegionalMovementWindow {
public:
    ~RegionalMovementWindow();
    RegionalMovementWindow(RegionalMovementWindow&&) noexcept;
    RegionalMovementWindow& operator=(RegionalMovementWindow&&) noexcept;
    MovementSource& source() noexcept;
    const RegionalMovementEndpoints& endpoints() const noexcept;
    SourceRevision revision() const noexcept;
    bool current() const noexcept;
    std::optional<GroundCorridorSurface> corridorSurface() const noexcept;
    std::size_t residentBytes() const noexcept;
    NavigationRoutingDomains routingDomains() const noexcept;
    bool sharesMovementSelection(const RegionalMovementWindow&) const noexcept;

    static RegionalMovementBuild
    build(RegionalMovementProvider&,
          const RegionalMovementRequest&,
          std::size_t maximumLoadBytes,
          WorkBudget&,
          std::pmr::memory_resource&,
          NavigationRoutingDomains = NavigationRoutingDomains::groundAndVolume,
          const NavigationConfiguration* selection = nullptr);

private:
    friend class NavigationBuilder;
    bool bindRoutingDomains(NavigationRoutingDomains) noexcept;
    bool usesMovementSelection(const NavigationConfiguration&) const noexcept;
    struct Storage;
    explicit RegionalMovementWindow(std::unique_ptr<Storage>) noexcept;
    std::unique_ptr<Storage> storage_;
};
struct RegionalMovementBuild {
    SearchSourceStatus status;
    std::optional<RegionalMovementWindow> window;
    RegionalMovementStatistics statistics;
    // Present only for a missing region reported by the provider itself.
    std::optional<SourceRevision> missingRegion{};
};
} // namespace rgn
