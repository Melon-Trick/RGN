// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/configuration.h>
#include "../movement/catalogue.h"
#include "../movement/declaration.h"
#include <rgn/support/shared_resource_allocator.h>
#include <algorithm>
#include <cmath>

namespace rgn {
namespace navigation_detail {
struct MovementConfiguration {
    explicit MovementConfiguration(std::pmr::memory_resource& memory)
        : entries(&memory), choices(&memory) {}
    std::pmr::vector<ResolvedMovement> entries;
    std::pmr::vector<MovementChoice> choices;
};
}
std::span<const ResolvedMovement> NavigationConfiguration::movements() const noexcept {
    return data_->movements ? std::span<const ResolvedMovement>(data_->movements->entries)
                            : std::span<const ResolvedMovement>{};
}
std::span<const MovementChoice> NavigationConfiguration::movementChoices() const noexcept {
    return data_->movements ? std::span<const MovementChoice>(data_->movements->choices)
                            : std::span<const MovementChoice>{};
}
ResolvedMovementLookup NavigationConfiguration::findMovement(std::string_view key,
                                                             WorkBudget& work) const noexcept {
    // M visited entries and K bytes per equal-length key: O(M + E*K) work
    // for E equal-length entries, O(1) scratch. Admit each entry and the
    // contents to be compared before reading them. Revision costs are separate.
    for (const auto& value : movements()) {
        if (!work.consume(1))
            return {SearchSourceStatus::workLimit};
        const auto candidate = value.entry->key();
        if (candidate.size() != key.size())
            continue;
        if (!work.consume(key.size()))
            return {SearchSourceStatus::workLimit};
        if (candidate == key)
            return value.entry->choice().model->revision() == value.entry->modelRevision()
                       ? ResolvedMovementLookup{SearchSourceStatus::ready, value.entry.get()}
                       : ResolvedMovementLookup{SearchSourceStatus::stale};
    }
    return {SearchSourceStatus::unsupported};
}
SearchSourceStatus checkDistinctMovementChoice(std::span<const MovementChoice> existing,
                                               const MovementChoice& choice,
                                               WorkBudget& work) noexcept {
    using Status = SearchSourceStatus;
    for (const auto& used : existing) {
        if (!work.consume(1))
            return Status::workLimit;
        if (used.model != choice.model)
            continue;
        if (!work.consume(1))
            return Status::workLimit;
        if (used.maximumDistance != choice.maximumDistance)
            continue;
        if (!work.consume(1))
            return Status::workLimit;
        if (used.durations.size() != choice.durations.size())
            continue;
        if (!work.consume(choice.durations.size()))
            return Status::workLimit;
        if (std::ranges::equal(used.durations, choice.durations))
            return Status::invalid;
    }
    return Status::ready;
}
namespace {
using Issue = MovementCatalogueStatus;
struct Failure {
    ConfigurationStatus status;
    Issue issue;
};
void require(bool value, Issue issue) {
    if (!value)
        throw Failure{ConfigurationStatus::movement, issue};
}
void permit(bool value, Issue issue = Issue::invalidSettings) {
    if (!value)
        throw Failure{ConfigurationStatus::forbiddenOverride, issue};
}
bool nonnegative(double value) {
    return std::isfinite(value) && value >= 0;
}
bool same(SourceRevision a, SourceRevision b) {
    return a == b;
}
bool lessRevision(SourceRevision a, SourceRevision b) {
    return a.identity < b.identity || (a.identity == b.identity && a.revision < b.revision);
}
struct Working {
    std::optional<MovementDescription> description;
    std::shared_ptr<const MovementModel> model;
    SourceRevision revision;
    MovementGeneration generation;
    MovementOrigins origins;
    bool changed{};
    explicit Working(const ResolvedMovement& source)
        : description(source.entry->description()), model(source.entry->choice().model),
          revision(source.entry->modelRevision()),
          generation(source.entry->generation()),
          origins(source.origins) {}
};
class Resolution {
public:
    Resolution(MovementCatalogueLimits limits,
               WorkBudget& work,
               const std::shared_ptr<QuotaResource>& memory)
        : limits_(limits), work_(work), memory_(memory), profile_(memory.get()),
          profileIndex_(memory.get()), requested_(memory.get()), requestIndex_(memory.get()),
          profilePatches_(memory.get()), requestPatches_(memory.get()) {}
    void charge(std::uint64_t amount = 1) {
        require(work_.consume(amount), Issue::workLimit);
    }
    bool less(std::string_view a, std::string_view b) {
        charge(std::min(a.size(), b.size()));
        charge();
        return a < b;
    }
    void generation(MovementGeneration value, std::size_t& count) {
        require(nonnegative(value.maximumDistance) && !value.durations.empty(),
                Issue::invalidSettings);
        require(value.durations.size() <= limits_.maximumDurations - count, Issue::durationLimit);
        count += value.durations.size();
        for (const auto duration : value.durations) {
            charge();
            require(std::isfinite(duration) && duration > 0, Issue::invalidSettings);
        }
    }
    void index(std::pmr::vector<const ResolvedMovement*>& output,
               std::span<const ResolvedMovement> values) {
        output.reserve(values.size());
        for (const auto& value : values) {
            charge();
            output.push_back(&value);
        }
        sortIndex(output);
    }
    void sortIndex(std::pmr::vector<const ResolvedMovement*>& output) {
        std::sort(output.begin(), output.end(), [&](auto* a, auto* b) {
            return less(a->entry->key(), b->entry->key());
        });
        for (std::size_t i = 1; i < output.size(); ++i) {
            charge();
            require(output[i - 1]->entry->key() != output[i]->entry->key(), Issue::duplicateKey);
        }
    }
    const ResolvedMovement* find(const std::pmr::vector<const ResolvedMovement*>& values,
                                 std::string_view key) {
        const auto found =
            std::lower_bound(values.begin(), values.end(), key, [&](auto* entry, auto name) {
                return less(entry->entry->key(), name);
            });
        return found != values.end() && (*found)->entry->key() == key ? *found : nullptr;
    }
    const MovementOverride* patch(const std::pmr::vector<const MovementOverride*>& values,
                                  std::string_view key) {
        const auto found =
            std::lower_bound(values.begin(), values.end(), key, [&](auto* entry, auto name) {
                return less(entry->key, name);
            });
        return found != values.end() && (*found)->key == key ? *found : nullptr;
    }
    void validateProfile() {
        require(profile_.size() <= limits_.maximumEntries, Issue::entryLimit);
        std::size_t keys{}, durations{};
        for (const auto& value : profile_) {
            charge();
            const auto& entry = *value.entry;
            require(entry.key().size() <= limits_.maximumKeyBytes - keys, Issue::keyLimit);
            keys += entry.key().size();
            charge(entry.key().size());
            generation(entry.generation(), durations);
            require(entry.choice().model->revision() == entry.modelRevision(), Issue::stale);
        }
        index(profileIndex_, profile_);
    }
    void select(const MovementRequestOverrides* request, MovementRequestPolicy policy) {
        if (request && request->selection) {
            permit(policy.selection);
            require(request->selection->size() <= limits_.maximumEntries, Issue::entryLimit);
            requested_.reserve(request->selection->size());
            for (const auto key : *request->selection) {
                charge();
                const auto* entry = find(profileIndex_, key);
                permit(entry, Issue::unknownKey);
                requested_.push_back(entry);
            }
        } else {
            requested_.reserve(profile_.size());
            for (const auto& entry : profile_) {
                charge();
                requested_.push_back(&entry);
            }
        }
        requestIndex_ = requested_;
        sortIndex(requestIndex_);
    }
    void patches(std::span<const MovementOverride> values,
                 std::pmr::vector<const MovementOverride*>& output,
                 bool request,
                 MovementRequestPolicy policy) {
        require(values.size() <= limits_.maximumEntries, Issue::entryLimit);
        output.reserve(values.size());
        std::size_t keys{}, durations{};
        for (const auto& value : values) {
            charge();
            require(!value.key.empty() && (value.definition || value.objective || value.generation)
                        && !(value.definition && value.objective),
                    Issue::invalidSettings);
            require(value.key.size() <= limits_.maximumKeyBytes - keys, Issue::keyLimit);
            keys += value.key.size();
            charge(value.key.size());
            const auto* selected = find(request ? requestIndex_ : profileIndex_, value.key);
            require(selected, Issue::unknownKey);
            if (request) {
                permit(!value.definition && (!value.objective || policy.objective)
                       && (!value.generation || policy.generation));
            }
            if (value.definition) {
                if (const auto* d = std::get_if<MovementDescription>(&value.definition->value))
                    require(bool(MovementBuilder(*d).description()), Issue::invalidSettings);
                else {
                    const auto& model =
                        std::get<std::shared_ptr<const MovementModel>>(value.definition->value);
                    require(bool(model), Issue::invalidSettings);
                    require(model->revision() == value.definition->modelRevision, Issue::stale);
                }
            }
            if (value.objective) {
                require(nonnegative(value.objective->value.costPerSecond)
                            && nonnegative(value.objective->value.fixedCost),
                        Issue::invalidSettings);
            }
            if (value.generation)
                generation(*value.generation, durations);
            output.push_back(&value);
        }
        std::sort(
            output.begin(), output.end(), [&](auto* a, auto* b) { return less(a->key, b->key); });
        for (std::size_t i = 1; i < output.size(); ++i) {
            charge();
            require(output[i - 1]->key != output[i]->key, Issue::duplicateKey);
        }
    }
    void apply(Working& value, const MovementOverride* patch, ConfigurationOrigin origin) {
        if (!patch)
            return;
        charge();
        if (patch->definition) {
            const auto& replacement = *patch->definition;
            if (const auto* description = std::get_if<MovementDescription>(&replacement.value)) {
                require(replacement.modelRevision != value.revision, Issue::revisionConflict);
                value.description = *description;
                value.model.reset();
            } else {
                value.model = std::get<std::shared_ptr<const MovementModel>>(replacement.value);
                value.description.reset();
            }
            value.revision = replacement.modelRevision;
            value.origins.definition = origin;
            value.origins.objective = origin;
        }
        if (patch->objective) {
            require(bool(value.description), Issue::unsupported);
            require(patch->objective->modelRevision != value.revision, Issue::revisionConflict);
            value.description->objective = patch->objective->value;
            value.model.reset();
            value.revision = patch->objective->modelRevision;
            value.origins.objective = origin;
        }
        if (patch->generation) {
            value.generation = *patch->generation;
            value.origins.generation = origin;
        }
        const auto reach = movement_detail::resolveReach(value.generation, value.description);
        require(reach == Issue::ready, reach);
        value.changed = true;
    }
    void restrictive(MovementGeneration requested, MovementGeneration allowed) {
        permit(requested.maximumDistance <= allowed.maximumDistance);
        permit(requested.durations.size() <= allowed.durations.size());
        std::pmr::vector<double> sorted(
            allowed.durations.begin(), allowed.durations.end(), memory_.get());
        std::pmr::vector<double> subset(
            requested.durations.begin(), requested.durations.end(), memory_.get());
        std::sort(sorted.begin(), sorted.end(), [&](double a, double b) {
            charge();
            return a < b;
        });
        std::sort(subset.begin(), subset.end(), [&](double a, double b) {
            charge();
            return a < b;
        });
        permit(std::includes(
            sorted.begin(), sorted.end(), subset.begin(), subset.end(), [&](double a, double b) {
                charge();
                return a < b;
            }));
    }
    std::shared_ptr<navigation_detail::MovementConfiguration>
    run(const MovementCatalogue* catalogue,
        std::span<const std::string_view> selection,
        std::span<const ResolvedMovement> inherited,
        std::span<const MovementOverride> overrides,
        const MovementRequestOverrides* request,
        MovementRequestPolicy policy,
        MovementConfigurationStatistics& statistics) {
        // C available entries, M profile choices, R overrides (R <= 2*M), K
        // maximum key length and D input durations: setup time is
        // O(K*(M*log(C+1)+(M+R)*log(M+1))+D*log(D+1)+C*log(M+1)).
        // Scratch O(M+R+D), retained table O(M) plus changed key/duration/model
        // storage. Models are constructed at most once per resulting entry.
        // Host metadata callbacks, upstream allocation/reclamation and navigation
        // string/value copying have separately bounded inputs/costs; no speedup
        // or per-agent constant-memory claim. Shared profiles keep one table.
        require((catalogue ? selection.size() : inherited.size()) <= limits_.maximumEntries,
                Issue::entryLimit);
        profile_.reserve(catalogue ? selection.size() : inherited.size());
        if (catalogue) {
            const auto entries = catalogue->entries();
            constexpr auto common = ConfigurationOrigin::common;
            for (const auto key : selection) {
                charge();
                const auto found = std::lower_bound(
                    entries.begin(), entries.end(), key, [&](const auto& entry, auto name) {
                        return less(entry->key(), name);
                    });
                require(found != entries.end() && (*found)->key() == key, Issue::unknownKey);
                profile_.push_back({*found, {common, common, common}});
            }
        } else
            for (const auto& value : inherited) {
                charge();
                profile_.push_back(value);
            }
        validateProfile();
        select(request, policy);
        patches(overrides, profilePatches_, false, policy);
        // Validate every profile override, including movements later excluded by
        // a request. Applying to a fixed-size descriptor allocates no model.
        for (const auto* patch : profilePatches_) {
            Working value(*find(profileIndex_, patch->key));
            apply(value, patch, ConfigurationOrigin::profile);
        }
        patches(request ? request->overrides : std::span<const MovementOverride>{},
                requestPatches_,
                true,
                policy);
        auto output = std::allocate_shared<navigation_detail::MovementConfiguration>(
            SharedResourceAllocator<navigation_detail::MovementConfiguration>(memory_), *memory_);
        output->entries.reserve(requested_.size());
        output->choices.reserve(requested_.size());
        std::size_t keys{}, durations{};
        for (const auto* original : requested_) {
            charge();
            Working value(*original);
            apply(value,
                  patch(profilePatches_, original->entry->key()),
                  ConfigurationOrigin::profile);
            const auto* change = patch(requestPatches_, original->entry->key());
            const auto allowed = value.generation;
            apply(value, change, ConfigurationOrigin::request);
            if (change && change->generation)
                restrictive(value.generation, allowed);
            require(original->entry->key().size() <= limits_.maximumKeyBytes - keys,
                    Issue::keyLimit);
            keys += original->entry->key().size();
            generation(value.generation, durations);
            std::shared_ptr<const CatalogueMovement> entry = original->entry;
            if (value.changed) {
                if (!value.model)
                    value.model = movement_detail::allocateDeclaration(
                        *value.description, value.revision, memory_);
                entry = movement_detail::CatalogueAccess::create(original->entry->key(),
                                                                 value.description,
                                                                 std::move(value.model),
                                                                 value.revision,
                                                                 value.generation,
                                                                 memory_);
                ++statistics.changedEntries;
            } else
                ++statistics.sharedEntries;
            require(entry->choice().model->revision() == entry->modelRevision(), Issue::stale);
            output->choices.push_back(entry->choice());
            output->entries.push_back({std::move(entry), value.origins});
        }
        std::pmr::vector<const CatalogueMovement*> identities(memory_.get());
        identities.reserve(output->entries.size() + profile_.size());
        for (const auto& value : profile_) {
            charge();
            identities.push_back(value.entry.get());
        }
        for (const auto& value : output->entries) {
            charge();
            identities.push_back(value.entry.get());
        }
        std::sort(identities.begin(), identities.end(), [&](const auto* a, const auto* b) {
            charge();
            return lessRevision(a->modelRevision(), b->modelRevision());
        });
        for (std::size_t i = 1; i < identities.size(); ++i) {
            charge();
            const auto* a = identities[i - 1];
            const auto* b = identities[i];
            require(!same(a->modelRevision(), b->modelRevision())
                        || a->choice().model == b->choice().model,
                    Issue::revisionConflict);
        }
        // Stream the common catalogue against O(M) sorted references instead of
        // copying its C entries per profile: O(C log(M+1)) checks, O(M) scratch.
        if (catalogue && !identities.empty())
            for (const auto& entry : catalogue->entries()) {
                charge();
                const auto found =
                    std::lower_bound(identities.begin(),
                                     identities.end(),
                                     entry->modelRevision(),
                                     [&](const auto* value, auto revision) {
                                         charge();
                                         return lessRevision(value->modelRevision(), revision);
                                     });
                if (found != identities.end()
                    && same((*found)->modelRevision(), entry->modelRevision()))
                    require((*found)->choice().model == entry->choice().model,
                            Issue::revisionConflict);
            }
        statistics.selected = output->entries.size();
        return output;
    }

private:
    MovementCatalogueLimits limits_;
    WorkBudget& work_;
    std::shared_ptr<QuotaResource> memory_;
    std::pmr::vector<ResolvedMovement> profile_;
    std::pmr::vector<const ResolvedMovement*> profileIndex_, requested_, requestIndex_;
    std::pmr::vector<const MovementOverride*> profilePatches_, requestPatches_;
};
}
NavigationConfigurationResult
NavigationConfigurationBuilder::resolve(SourceRevision revision,
                                        NavigationResolutionLimits limits,
                                        WorkBudget& work,
                                        std::pmr::memory_resource& upstream) const {
    if (busy_) {
        fault_ = true;
        return {ConfigurationStatus::invalidSettings, {}};
    }
    busy_ = true;
    fault_ = false;
    struct Leave {
        bool& busy;
        ~Leave() {
            busy = false;
        }
    } leave{busy_};
    const auto before = work.used();
    std::shared_ptr<QuotaResource> memory;
    try {
        if (!work.consume(1))
            return {ConfigurationStatus::workLimit, {}, Issue::workLimit};
        auto result =
            resolveNavigation(revision, limits.maximumStrategyKeyLength, &limits, &work, &upstream);
        if (!result.data)
            return publish(std::move(result));
        auto& output = *result.data;
        const bool inherited = base_ && base_->hasMovements();
        if (!catalogue_ && !inherited) {
            require(!movementRequest_ && !movementPolicy_, Issue::invalidSettings);
            if (fault_)
                return {ConfigurationStatus::invalidSettings, {}};
            return publish(std::move(result));
        }
        const auto policy = movementPolicy_
                                ? movementPolicy_
                                : (inherited ? base_->data_->movementPolicy : std::nullopt);
        require(bool(policy), Issue::invalidSettings);
        if (inherited) {
            const auto& allowed = *base_->data_->movementPolicy;
            permit((!policy->selection || allowed.selection)
                   && (!policy->objective || allowed.objective)
                   && (!policy->generation || allowed.generation));
        }
        output.movementPolicy = policy;
        const auto catalogueRevision =
            catalogue_ ? catalogue_->revision() : base_->data_->movementProvenance->catalogue;
        const auto profileRevision =
            catalogue_ ? movementProfileRevision_ : base_->data_->movementProvenance->profile;
        output.movementProvenance = MovementConfigurationProvenance{
            revision, catalogueRevision, profileRevision, movementRequestRevision_};
        if (movementRequest_ && movementRequest_->selection)
            output.movementProvenance->selection = ConfigurationOrigin::request;
        auto& statistics = output.movementStatistics;
        if (inherited
            && (!movementRequest_
                || (!movementRequest_->selection && movementRequest_->overrides.empty()))) {
            std::size_t keys{}, durations{};
            require(base_->movements().size() <= limits.movements.maximumEntries,
                    Issue::entryLimit);
            for (const auto& value : base_->movements()) {
                require(work.consume(1), Issue::workLimit);
                const auto choice = value.entry->choice();
                require(value.entry->key().size() <= limits.movements.maximumKeyBytes - keys,
                        Issue::keyLimit);
                keys += value.entry->key().size();
                require(choice.durations.size() <= limits.movements.maximumDurations - durations,
                        Issue::durationLimit);
                durations += choice.durations.size();
                require(choice.model->revision() == value.entry->modelRevision(), Issue::stale);
            }
            output.movements = base_->data_->movements;
            statistics.sharedTable = true;
            statistics.selected = base_->movements().size();
            statistics.sharedEntries = statistics.selected;
        } else {
            memory = std::allocate_shared<QuotaResource>(
                std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
                limits.movements.maximumBytes,
                upstream);
            {
                Resolution resolution(limits.movements, work, memory);
                output.movements = resolution.run(catalogue_,
                                                  selection_,
                                                  inherited ? base_->movements()
                                                            : std::span<const ResolvedMovement>{},
                                                  movementOverrides_,
                                                  movementRequest_,
                                                  *policy,
                                                  statistics);
            }
            statistics.residentBytes = memory->resident();
            statistics.peakBytes = memory->peak();
            statistics.quotaControlBytes = sizeof(QuotaResource);
        }
        require(!work.exhausted(), Issue::workLimit);
        if (fault_)
            return {ConfigurationStatus::invalidSettings, {}};
        statistics.work = work.used() - before;
        return publish(std::move(result));
    } catch (Failure failure) {
        return {failure.status, {}, failure.issue};
    } catch (const std::bad_alloc&) {
        return {ConfigurationStatus::movement,
                {},
                memory && memory->exhausted() ? Issue::memoryLimit : Issue::allocationFailure};
    } catch (...) {
        return {ConfigurationStatus::movement, {}, Issue::invalidSettings};
    }
}
}
