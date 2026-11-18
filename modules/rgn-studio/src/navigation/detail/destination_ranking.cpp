// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "destination_ranking.h"
#include "mixed_route.h"
#include "simulation/movement_descriptions.h"

namespace rgn::studio::navigation_detail {
namespace {
// Owns the sampler port; the SceneJourney owns the world and discards all
// borrowers before publishing a new revision. No geometry/sample copy.
class RankSampler final : public GroundSamplerProvider,
                          public GroundStateSampler,
                          public std::enable_shared_from_this<RankSampler> {
public:
    RankSampler(simulation::SceneWorld& world, MovementBody body) : world_(world), body_(body) {}
    GroundSamplerAcquisition acquire(MovementBody body, WorkContext&) override {
        return body.value == body_.value
                   ? GroundSamplerAcquisition{SearchSourceStatus::ready, shared_from_this()}
                   : GroundSamplerAcquisition{SearchSourceStatus::invalid, {}};
    }
    SourceRevision revision() const noexcept override {
        return world_.revision();
    }
    SearchSourceStatus sample(const GroundMesh& mesh,
                              std::uint32_t polygon,
                              Vec3 position,
                              GroundStateSink& sink,
                              WorkContext& context) override {
        return world_.sample(mesh, polygon, position, sink, context);
    }

private:
    simulation::SceneWorld& world_;
    MovementBody body_;
};
}
NavigationDestinationBuild rankMixedDestinations(NavigationBuilder& builder,
                                                 const PreviewScene& scene,
                                                 simulation::SceneWorld& world,
                                                 const JourneySettings& settings,
                                                 MovementBody body,
                                                 MovementState origin,
                                                 std::span<const NavigationDestination> candidates,
                                                 SourceRevision revision,
                                                 WorkContext& context) {
    if (!scene.ground().mesh || !scene.volume().volume || world.revision() != scene.revision())
        return {{NavigationIssue::stale}, {}, {}};
    constexpr auto ground = NavigationSourceDomain::ground;
    constexpr auto volume = NavigationSourceDomain::volume;
    const auto& volumeInput = *settings.volume;
    const auto& mixed = *settings.mixed;
    const auto volumeOrigin = scene.volume().volume->origin();
    const auto domain = origin.support ? ground : volume;
    if (domain == volume) {
        const auto local = origin.position - volumeOrigin;
        if (!local.finite() || local + volumeOrigin != origin.position)
            return {{NavigationIssue::source, SearchSourceStatus::numericRange}, {}, {}};
        if (scene.volume().volume->bounds().classify(local) == PointRelation::outside)
            return {{NavigationIssue::source, SearchSourceStatus::missingData}, {}, {}};
        origin.position = local;
    }
    constexpr auto portsPerSite = 3;
    constexpr auto transfersPerSite = 2;
    constexpr auto sites = std::tuple_size_v<decltype(MixedJourneySettings::ports)>;
    std::array<NavigationSourcePort, portsPerSite * sites> ports{};
    std::array<NavigationSourceTransfer, transfersPerSite * sites> transfers{};
    namespace keys = simulation::demonstration::keys;
    constexpr std::array<std::string_view, 1> groundKeys{keys::walk}, volumeKeys{keys::flight};
    for (std::size_t index = 0; index < mixed.ports.size(); ++index) {
        if (!context.work.consume(world.platforms.size()))
            return {{NavigationIssue::workLimit}, {}, {}};
        const auto& port = mixed.ports[index];
        const auto groundState = mixedGroundPort(world, scene.definition().origin, port);
        if (!groundState.support)
            return {{NavigationIssue::movement,
                     SearchSourceStatus::ready,
                     SearchCreationStatus::ready,
                     MovementStatus::refused,
                     MovementRefusal::support},
                    {},
                    {}};
        const auto offset = index * portsPerSite;
        ports[offset] = {ground, groundState};
        ports[offset + 1] = {volume, {port.airborne, port.departureVelocity, {}, 0}};
        ports[offset + 2] = {volume, {port.airborne, port.departureVelocity * -1, {}, 0}};
        transfers[index * transfersPerSite] = {offset, offset + 1, keys::transfer, mixed.duration};
        transfers[index * transfersPerSite + 1] = {
            offset + 2, offset, keys::transfer, mixed.duration};
    }
    // Fixed declared ports plus the caller's candidates. Both route directions
    // share their geometry and host sampler. The provider/source quotas apply
    // before any child table publication; no copied mesh or alternate solver.
    const NavigationSourceComposition source{
        NavigationGroundDomain{scene.ground().mesh,
                               std::make_shared<RankSampler>(world, body),
                               settings.generation,
                               settings.sourceLimits,
                               groundKeys},
        NavigationVolumeDomain{scene.volume().volume,
                               volumeInput.variants,
                               volumeInput.source,
                               volumeKeys,
                               volumeOrigin,
                               {},
                               {},
                               {}},
        ports,
        transfers,
        domain,
        domain,
        {settings.searchLimits.maximumStates,
         transfers.size(),
         groundKeys.size() + volumeKeys.size() + transfers.size(),
         keys::walk.size() + keys::flight.size() + transfers.size() * keys::transfer.size(),
         settings.searchLimits.maximumBytes,
         settings.sequenceLimits.maximumScratchBytes}};
    return builder.composition(source).rank(
        agent(body).from(domain, origin), candidates, revision, context.work, context.memory);
}
}
