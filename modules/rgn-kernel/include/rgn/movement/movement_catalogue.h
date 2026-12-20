// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/movement/movement_builder.h>
#include <memory_resource>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace rgn {
enum class MovementReach {
    explicitDistance,
    fromModel
};
struct MovementGeneration {
    // Existing explicit distances restrict discovery independently of physics.
    // In automatic mode this field is filled by catalogue/profile resolution.
    double maximumDistance;
    std::span<const double> durations;
    MovementReach reach{MovementReach::explicitDistance};

    static MovementGeneration automatic(std::span<const double> durations) noexcept {
        return {0, durations, MovementReach::fromModel};
    }
};
struct MovementCatalogueInput {
    std::string_view key;
    SourceRevision modelRevision;
    std::variant<MovementDescription, std::shared_ptr<const MovementModel>> definition;
    MovementGeneration generation;
};
struct MovementCatalogueLimits {
    std::size_t maximumEntries, maximumKeyBytes, maximumDurations, maximumBytes;
};
enum class MovementCatalogueStatus {
    ready,
    invalidSettings,
    duplicateKey,
    unknownKey,
    revisionConflict,
    stale,
    unsupported,
    entryLimit,
    keyLimit,
    durationLimit,
    workLimit,
    memoryLimit,
    allocationFailure
};
struct MovementCatalogueStatistics {
    std::uint64_t work{};
    std::size_t entries{}, keyBytes{}, durations{}, sharedEntries{}, externalModels{};
    // New allocation owner's requested live/peak bytes, NOT all inherited
    // entry/model storage. Peak includes construction scratch and vector growth.
    std::size_t residentBytes{}, peakBytes{}, quotaControlBytes{};
};
class MovementCatalogueBuilder;
namespace movement_detail {
struct CatalogueAccess;
}
class CatalogueMovement {
public:
    CatalogueMovement(const CatalogueMovement&) = delete;
    CatalogueMovement& operator=(const CatalogueMovement&) = delete;
    std::string_view key() const noexcept {
        return key_;
    }
    SourceRevision modelRevision() const noexcept {
        return revision_;
    }
    const std::optional<MovementDescription>& description() const noexcept {
        return description_;
    }
    // Durations borrow this entry until a source builder copies them. Keeping
    // only the returned model alive does not keep the duration span alive.
    MovementChoice choice() const noexcept {
        return {model_, maximumDistance_, durations_};
    }
    MovementGeneration generation() const noexcept {
        return {maximumDistance_, durations_, reach_};
    }
    bool externalModel() const noexcept {
        return !description_;
    }

private:
    friend struct movement_detail::CatalogueAccess;
    CatalogueMovement(std::string_view,
                      std::optional<MovementDescription>,
                      std::shared_ptr<const MovementModel>,
                      SourceRevision,
                      MovementGeneration,
                      std::pmr::memory_resource&);
    std::pmr::string key_;
    std::optional<MovementDescription> description_;
    std::shared_ptr<const MovementModel> model_;
    SourceRevision revision_;
    double maximumDistance_;
    MovementReach reach_;
    std::pmr::vector<double> durations_;
};
namespace movement_detail {
struct CatalogueStorage;
}
class MovementCatalogue {
public:
    SourceRevision revision() const noexcept;
    // Sorted byte keys, no reserved behaviors or normalization. O(K log C)
    // lookup, O(1) new storage, excluding shared ownership operations.
    std::shared_ptr<const CatalogueMovement> find(std::string_view) const noexcept;
    // Borrowed directory; individual entries can be retained independently.
    std::span<const std::shared_ptr<const CatalogueMovement>> entries() const noexcept;
    MovementCatalogueStatistics statistics() const noexcept;

private:
    friend class MovementCatalogueBuilder;
    explicit MovementCatalogue(std::shared_ptr<const movement_detail::CatalogueStorage> data)
        : data_(std::move(data)) {}
    std::shared_ptr<const movement_detail::CatalogueStorage> data_;
};
struct MovementCatalogueBuild {
    MovementCatalogueStatus status;
    std::optional<MovementCatalogue> catalogue;
    MovementCatalogueStatistics statistics;
};
// Setup, owner-thread, synchronous, non-reentrant. Inputs/base are borrowed
// through build; output owns keys/durations/models. base shares unchanged entries
// without retaining its directory. entries adds NEW keys; replace requires a base
// key. Duplicate changes fail, independent of setter/input ordering.
// External models must stay immutable; their allocations are host-owned/excluded.
// The supplied PMR outlives ALL strong/weak catalogue/entry/model references.
// Allocation/reclamation uses the owner thread; shared ownership alone does
// not make the PMR or external callbacks safe for concurrent access.
// A bounded common upstream can cap simultaneously live versions. Local byte
// limit covers new payload/model/control/scratch allocations. The quota owner's
// own allocation uses upstream directly: quotaControlBytes reports sizeof its
// object, excluding standard control/allocator metadata (also upstream-owned).
class MovementCatalogueBuilder {
public:
    MovementCatalogueBuilder& base(const MovementCatalogue&) noexcept;
    MovementCatalogueBuilder& entries(std::span<const MovementCatalogueInput>) noexcept;
    MovementCatalogueBuilder& replace(std::span<const MovementCatalogueInput>) noexcept;
    MovementCatalogueBuild
    build(SourceRevision, MovementCatalogueLimits, WorkBudget&, std::pmr::memory_resource&) const;

private:
    const MovementCatalogue* base_{};
    std::span<const MovementCatalogueInput> entries_, replacements_;
};
}
