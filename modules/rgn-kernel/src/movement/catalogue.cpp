// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_catalogue.h>
#include "declaration.h"
#include "catalogue.h"
#include <rgn/support/shared_resource_allocator.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn {
namespace movement_detail {
MovementCatalogueStatus
resolveReach(MovementGeneration& generation,
             const std::optional<MovementDescription>& description) noexcept {
    using Status = MovementCatalogueStatus;
    if (generation.reach == MovementReach::explicitDistance)
        return Status::ready;
    if (generation.reach != MovementReach::fromModel)
        return Status::invalidSettings;
    if (!description)
        return Status::unsupported;
    // O(1) time and storage per changed entry, independent of graph size.
    // Spatial prediction checks the same displacement length as the sources.
    // A projected range says nothing about displacement along gravity. Keep
    // all finite 3D distances in that case, leaving projected checks to the
    // model. Worst case O(N*C) per Ground expansion for N states and C choices,
    // still under the existing credit ceiling, with no retained edge list.
    generation.maximumDistance = description->metric == MovementMetric::spatial
                                     ? description->limits.maximumRange
                                     : std::numeric_limits<double>::max();
    return Status::ready;
}
struct CatalogueStorage {
    CatalogueStorage(SourceRevision r, std::pmr::memory_resource& memory)
        : revision(r), entries(&memory) {}
    SourceRevision revision;
    std::pmr::vector<std::shared_ptr<const CatalogueMovement>> entries;
    MovementCatalogueStatistics statistics;
};
}
namespace {
using Status = MovementCatalogueStatus;
struct Failure {
    Status status;
};
void require(bool value, Status status) {
    if (!value)
        throw Failure{status};
}
}
CatalogueMovement::CatalogueMovement(std::string_view key,
                                     std::optional<MovementDescription> description,
                                     std::shared_ptr<const MovementModel> model,
                                     SourceRevision revision,
                                     MovementGeneration generation,
                                     std::pmr::memory_resource& memory)
    : key_(key, &memory), description_(description), model_(std::move(model)), revision_(revision),
      maximumDistance_(generation.maximumDistance), reach_(generation.reach),
      durations_(generation.durations.begin(), generation.durations.end(), &memory) {}
std::shared_ptr<const CatalogueMovement>
movement_detail::CatalogueAccess::create(std::string_view key,
                                         std::optional<MovementDescription> description,
                                         std::shared_ptr<const MovementModel> model,
                                         SourceRevision revision,
                                         MovementGeneration generation,
                                         const std::shared_ptr<QuotaResource>& memory) {
    SharedResourceAllocator<CatalogueMovement> allocator(memory);
    auto* pointer = allocator.allocate(1);
    try {
        new (pointer)
            CatalogueMovement(key, description, std::move(model), revision, generation, *memory);
    } catch (...) {
        allocator.deallocate(pointer, 1);
        throw;
    }
    // shared_ptr calls this deleter if control allocation fails too.
    return std::shared_ptr<const CatalogueMovement>(
        pointer,
        [allocator](const CatalogueMovement* value) {
            auto* owned = const_cast<CatalogueMovement*>(value);
            owned->~CatalogueMovement();
            allocator.deallocate(owned, 1);
        },
        allocator);
}
SourceRevision MovementCatalogue::revision() const noexcept {
    return data_->revision;
}
std::span<const std::shared_ptr<const CatalogueMovement>>
MovementCatalogue::entries() const noexcept {
    return data_->entries;
}
MovementCatalogueStatistics MovementCatalogue::statistics() const noexcept {
    return data_->statistics;
}
std::shared_ptr<const CatalogueMovement>
MovementCatalogue::find(std::string_view key) const noexcept {
    const auto& entries = data_->entries;
    const auto found =
        std::lower_bound(entries.begin(), entries.end(), key, [](const auto& entry, auto name) {
            return entry->key() < name;
        });
    return found != entries.end() && (*found)->key() == key ? *found : nullptr;
}
MovementCatalogueBuilder& MovementCatalogueBuilder::base(const MovementCatalogue& value) noexcept {
    base_ = &value;
    return *this;
}
MovementCatalogueBuilder&
MovementCatalogueBuilder::entries(std::span<const MovementCatalogueInput> value) noexcept {
    entries_ = value;
    return *this;
}
MovementCatalogueBuilder&
MovementCatalogueBuilder::replace(std::span<const MovementCatalogueInput> value) noexcept {
    replacements_ = value;
    return *this;
}
MovementCatalogueBuild MovementCatalogueBuilder::build(SourceRevision revision,
                                                       MovementCatalogueLimits limits,
                                                       WorkBudget& work,
                                                       std::pmr::memory_resource& upstream) const {
    MovementCatalogueBuild result{Status::invalidSettings, {}, {}};
    const auto before = work.used();
    std::shared_ptr<QuotaResource> memory;
    std::shared_ptr<movement_detail::CatalogueStorage> data;
    try {
        const auto charge = [&](std::uint64_t amount = 1) {
            require(work.consume(amount), Status::workLimit);
        };
        charge();
        const auto old =
            base_ ? base_->entries() : std::span<const std::shared_ptr<const CatalogueMovement>>{};
        require(old.size() <= limits.maximumEntries
                    && entries_.size() <= limits.maximumEntries - old.size(),
                Status::entryLimit);
        require(replacements_.size() <= old.size(), Status::unknownKey);
        require(!base_ || (entries_.empty() && replacements_.empty())
                    || revision != base_->revision(),
                Status::revisionConflict);
        memory = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        data = std::allocate_shared<movement_detail::CatalogueStorage>(
            SharedResourceAllocator<movement_detail::CatalogueStorage>(memory), revision, *memory);
        data->entries.reserve(old.size() + entries_.size());
        {
            std::pmr::vector<std::shared_ptr<const CatalogueMovement>> changes(memory.get());
            // C final entries, R changes, K maximum key bytes, D admitted durations:
            // O(K*(C log C + R log C)+D) setup time, O(C+R) temporary references,
            // new entries O(sum keys + D + R) retained plus directory O(C).
            // Models/control included in the quota; callback, upstream allocator,
            // shared refcount/reclamation costs are additional. No speedup claim.
            const auto less = [&](std::string_view a, std::string_view b) {
                charge(std::min(a.size(), b.size()));
                charge();
                return a < b;
            };
            const auto lookup = [&](std::string_view key) {
                const auto found = std::lower_bound(
                    old.begin(), old.end(), key, [&](const auto& entry, auto name) {
                        return less(entry->key(), name);
                    });
                return found != old.end() && (*found)->key() == key;
            };
            const auto make = [&](const MovementCatalogueInput& input, bool replacement) {
                charge();
                require(!input.key.empty() && std::isfinite(input.generation.maximumDistance)
                            && input.generation.maximumDistance >= 0
                            && !input.generation.durations.empty(),
                        Status::invalidSettings);
                require(input.key.size() <= limits.maximumKeyBytes, Status::keyLimit);
                require(input.generation.durations.size() <= limits.maximumDurations,
                        Status::durationLimit);
                charge(input.key.size());
                require(lookup(input.key) == replacement,
                        replacement ? Status::unknownKey : Status::duplicateKey);
                for (const auto duration : input.generation.durations) {
                    charge();
                    require(std::isfinite(duration) && duration > 0, Status::invalidSettings);
                }
                std::optional<MovementDescription> description;
                std::shared_ptr<const MovementModel> model;
                if (const auto* value = std::get_if<MovementDescription>(&input.definition)) {
                    description = MovementBuilder(*value).description();
                    require(bool(description), Status::invalidSettings);
                    model = movement_detail::allocateDeclaration(
                        *description, input.modelRevision, memory);
                } else {
                    model = std::get<std::shared_ptr<const MovementModel>>(input.definition);
                    require(bool(model), Status::invalidSettings);
                    require(model->revision() == input.modelRevision, Status::stale);
                }
                auto generation = input.generation;
                const auto reach = movement_detail::resolveReach(generation, description);
                require(reach == Status::ready, reach);
                changes.push_back(movement_detail::CatalogueAccess::create(input.key,
                                                                           description,
                                                                           std::move(model),
                                                                           input.modelRevision,
                                                                           generation,
                                                                           memory));
            };
            for (const auto& input : entries_)
                make(input, false);
            for (const auto& input : replacements_)
                make(input, true);
            std::sort(changes.begin(), changes.end(), [&](const auto& a, const auto& b) {
                return less(a->key(), b->key());
            });
            for (std::size_t index = 1; index < changes.size(); ++index) {
                charge();
                require(changes[index - 1]->key() != changes[index]->key(), Status::duplicateKey);
            }
            for (const auto& entry : old) {
                charge();
                const auto found = std::lower_bound(
                    changes.begin(),
                    changes.end(),
                    entry->key(),
                    [&](const auto& change, auto key) { return less(change->key(), key); });
                if (found == changes.end() || (*found)->key() != entry->key()) {
                    data->entries.push_back(entry);
                    ++data->statistics.sharedEntries;
                }
            }
            for (auto& change : changes)
                data->entries.push_back(std::move(change));
            std::sort(data->entries.begin(),
                      data->entries.end(),
                      [&](const auto& a, const auto& b) { return less(a->key(), b->key()); });
            std::pmr::vector<const CatalogueMovement*> identities(memory.get());
            identities.reserve(data->entries.size());
            // Include the base even for replaced entries: two live versions may
            // not assign the same identity/revision to distinct model objects.
            for (const auto& entry : old) {
                charge();
                require(entry->choice().model->revision() == entry->modelRevision(), Status::stale);
                identities.push_back(entry.get());
            }
            for (const auto& entry : data->entries) {
                charge();
                auto& stats = data->statistics;
                require(entry->key().size() <= limits.maximumKeyBytes - stats.keyBytes,
                        Status::keyLimit);
                stats.keyBytes += entry->key().size();
                const auto choice = entry->choice();
                require(choice.durations.size() <= limits.maximumDurations - stats.durations,
                        Status::durationLimit);
                stats.durations += choice.durations.size();
                stats.externalModels += entry->externalModel();
                require(choice.model->revision() == entry->modelRevision(), Status::stale);
                identities.push_back(entry.get());
            }
            std::sort(identities.begin(), identities.end(), [&](const auto* a, const auto* b) {
                charge();
                const auto x = a->modelRevision(), y = b->modelRevision();
                return x.identity < y.identity
                       || (x.identity == y.identity && x.revision < y.revision);
            });
            for (std::size_t index = 1; index < identities.size(); ++index) {
                charge();
                const auto* a = identities[index - 1];
                const auto* b = identities[index];
                require(a->modelRevision() != b->modelRevision()
                            || a->choice().model == b->choice().model,
                        Status::revisionConflict);
            }
        }
        auto& stats = data->statistics;
        stats.entries = data->entries.size();
        stats.work = work.used() - before;
        stats.residentBytes = memory->resident();
        stats.peakBytes = memory->peak();
        stats.quotaControlBytes = sizeof(QuotaResource);
        result = {Status::ready, MovementCatalogue(data), stats};
    } catch (Failure failure) {
        result.status = failure.status;
    } catch (const std::bad_alloc&) {
        result.status =
            memory && memory->exhausted() ? Status::memoryLimit : Status::allocationFailure;
    } catch (...) {
        result.status = Status::invalidSettings;
    }
    if (!result.catalogue) {
        result.statistics.work = work.used() - before;
        if (memory)
            result.statistics.peakBytes = memory->peak();
    }
    return result;
}
}
