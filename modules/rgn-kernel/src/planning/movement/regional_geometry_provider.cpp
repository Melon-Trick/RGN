// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/planning/regional_geometry_provider.h>
#include <rgn/navigation/configuration.h>

namespace rgn {
namespace {
using Status = SearchSourceStatus;
}

RegionalGeometryMovementProvider::RegionalGeometryMovementProvider(
    RegionalGeometryCache& cache,
    RegionalGeometryDescriptionSource& source,
    MovementBody body) noexcept
    : cache_(cache), source_(source), body_(body) {}

RegionalMovementLoad RegionalGeometryMovementProvider::load(SourceRevision revision,
                                                            WorkBudget& work,
                                                            std::pmr::memory_resource& memory) {
    return prepare(revision, nullptr, work, memory);
}

RegionalMovementLoad
RegionalGeometryMovementProvider::loadSelected(SourceRevision revision,
                                               const NavigationConfiguration& selection,
                                               WorkBudget& work,
                                               std::pmr::memory_resource& memory) {
    if (!selection.hasMovements())
        return {Status::invalid, {}};
    return prepare(revision, &selection, work, memory);
}

RegionalMovementLoad
RegionalGeometryMovementProvider::prepare(SourceRevision revision,
                                          const NavigationConfiguration* selection,
                                          WorkBudget& work,
                                          std::pmr::memory_resource& memory) {
    if (!work.consume(1))
        return {Status::workLimit, {}};
    std::pmr::monotonic_buffer_resource scratch(&memory);
    WorkContext context{work, scratch};
    const auto described = source_.describe(revision, selection, context);
    if (work.exhausted())
        return {Status::workLimit, {}};
    if (described.status != Status::ready)
        return {described.status, {}};
    if (!described.region)
        return {Status::invalid, {}};
    const auto& region = *described.region;
    if (region.key.region != revision)
        return {Status::stale, {}};
    const auto* ground = std::get_if<RegionalGroundPreparation>(&region.preparation);
    const auto domain = ground ? NavigationSourceDomain::ground : NavigationSourceDomain::volume;
    if (region.key.domain != domain || (selection && !region.declared.empty())
        || (!selection && region.profileKeys))
        return {Status::invalid, {}};
    if (selection && !allowsRoutingDomain(selection->values().routingDomains, domain))
        return {Status::unsupported, {}};
    auto acquired = cache_.lookup(region.key, work);
    if (acquired.status != Status::ready)
        return {acquired.status, {}};

    std::pmr::vector<MovementChoice> subset(&memory);
    auto choices = region.declared;
    if (selection) {
        choices = selection->movementChoices();
        if (region.profileKeys) {
            if (region.profileKeys->size() > choices.size())
                return {Status::invalid, {}};
            subset.reserve(region.profileKeys->size());
            // K requested keys. Keep O(K) temporary choice views, with model
            // lookup and duplicate detection charged by the shared resolver.
            // Durations and model data remain borrowed from the live profile.
            for (const auto key : *region.profileKeys) {
                const auto found = selection->findMovement(key, work);
                if (!found.entry)
                    return {found.status, {}};
                auto choice = found.entry->choice();
                const auto distinct = checkDistinctMovementChoice(subset, choice, work);
                if (distinct != Status::ready)
                    return {distinct, {}};
                subset.push_back(std::move(choice));
            }
            choices = subset;
        }
    }
    auto built = ground ? buildRegionalGroundSource(std::move(acquired.geometry),
                                                    ground->sampler,
                                                    ground->anchors,
                                                    choices,
                                                    body_,
                                                    ground->settings,
                                                    ground->limits,
                                                    revision,
                                                    work,
                                                    memory)
                        : [&] {
                              const auto& air =
                                  std::get<RegionalVolumePreparation>(region.preparation);
                              return buildRegionalVolumeSource(std::move(acquired.geometry),
                                                               air.entry,
                                                               air.exit,
                                                               air.variants,
                                                               choices,
                                                               body_,
                                                               air.limits,
                                                               revision,
                                                               work,
                                                               memory);
                          }();
    if (!built.source)
        return {built.status, {}};
    return {Status::ready,
            LoadedMovementRegion{std::move(built.source),
                                 region.bounds,
                                 region.translation,
                                 region.rotation,
                                 region.maximumRoundTripError,
                                 region.maximumVelocityRoundTripError,
                                 domain}};
}
} // namespace rgn
