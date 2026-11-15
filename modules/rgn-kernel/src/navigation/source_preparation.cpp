// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "detail/source_preparation.h"
#include "path_preparation.h"
#include <rgn/planning/joined_movement.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <array>
#include <numeric>
#include <vector>

namespace rgn {
namespace {
using navigation_detail::require;
using navigation_detail::sourceStatus;
bool isGround(NavigationSourceDomain domain) {
    require(domain == NavigationSourceDomain::ground || domain == NavigationSourceDomain::volume,
            NavigationIssue::invalidInput);
    return domain == NavigationSourceDomain::ground;
}
void charge(WorkBudget& work, std::uint64_t count = 1) {
    require(work.consume(count), NavigationIssue::workLimit);
}
template <class T>
bool owned(const std::shared_ptr<T>& value) {
    return value && value.use_count() > 0;
}
void declared(const NavigationSourceComposition& input, NavigationSourceDomain domain) {
    require(isGround(domain) ? input.ground.has_value() : input.volume.has_value(),
            NavigationIssue::invalidSettings);
}
void checkEndpoints(const NavigationSourceComposition& input, NavigationRoutingDomains domains) {
    for (const auto domain : {input.initialDomain, input.terminalDomain}) {
        declared(input, domain);
        require(allowsRoutingDomain(domains, domain), NavigationIssue::unsupported);
    }
}
// Small unchanged ownership scheme for the existing single-domain builders.
// O(1) owners/control per opening, zero geometry copy. Source dies before
// dependencies, including aliases retained by solvers. Generation, host/model
// payloads, upstream allocation and retirement costs are excluded.
struct SourceRoot {
    std::shared_ptr<const GroundMesh> mesh;
    std::shared_ptr<GroundStateSampler> sampler;
    std::shared_ptr<const Volume> volume;
    std::unique_ptr<MovementSource> source;
};
struct CompositionLinks {
    CompositionLinks(std::size_t bytes, std::pmr::memory_resource& upstream)
        : memory(bytes, upstream), values(&memory) {}
    QuotaResource memory;
    std::pmr::vector<MovementSourceLink> values;
};
struct CompositionRoot {
    explicit CompositionRoot(std::size_t bytes, std::pmr::memory_resource& upstream)
        : linkOwner(std::make_shared<CompositionLinks>(bytes, upstream)), memory(linkOwner->memory),
          links(linkOwner->values), incoming(&memory), ports(&memory) {}
    // One source quota. A plan may keep an alias of the existing link table
    // after search retires, releasing geometry, indices and callbacks.
    std::shared_ptr<CompositionLinks> linkOwner;
    QuotaResource& memory;
    std::pmr::vector<MovementSourceLink>& links;
    std::shared_ptr<const GroundMesh> mesh;
    std::shared_ptr<GroundSamplerProvider> samplers;
    std::shared_ptr<GroundStateSampler> sampler;
    std::shared_ptr<const Volume> volume;
    std::pmr::vector<std::size_t> incoming;
    std::pmr::vector<SearchState> ports;
    std::unique_ptr<GroundMovementSource> groundSource;
    std::unique_ptr<MovementSource> volumeSource;
    std::optional<JoinedMovementSource> joined;
};
MovementChoice
lookup(const NavigationConfiguration& profile, std::string_view key, WorkBudget& work) {
    for (const auto& value : profile.movements()) {
        const auto candidate = value.entry->key();
        charge(work);
        charge(work, std::min(candidate.size(), key.size()));
        if (candidate == key) {
            const auto choice = value.entry->choice();
            sourceStatus(choice.model->revision() == value.entry->modelRevision()
                             ? SearchSourceStatus::ready
                             : SearchSourceStatus::stale);
            return choice;
        }
    }
    throw navigation_detail::Failure{{NavigationIssue::invalidSettings}};
}
void select(std::span<const std::string_view> keys,
            const NavigationConfiguration& profile,
            std::pmr::vector<MovementChoice>& choices,
            WorkBudget& work) {
    choices.reserve(keys.size());
    // R role keys, M selected entries, K compared key bytes, D durations:
    // O(R*M*K + R²*D) charged comparisons, O(R) scratch. Distinct ordered
    // generations may share one immutable model. Never union distances and
    // durations: that would create proposals the caller did not declare.
    // Model/entry/allocator callbacks and their storage are separate.
    for (const auto key : keys) {
        const auto choice = lookup(profile, key, work);
        for (const auto& used : choices) {
            charge(work);
            if (used.model != choice.model)
                continue;
            charge(work);
            if (used.maximumDistance != choice.maximumDistance)
                continue;
            charge(work);
            if (used.durations.size() != choice.durations.size())
                continue;
            charge(work, choice.durations.size());
            require(
                !std::equal(used.durations.begin(), used.durations.end(), choice.durations.begin()),
                NavigationIssue::invalidSettings);
        }
        choices.push_back(choice);
    }
}

MovementChoice transferChoice(const NavigationConfiguration& profile,
                              const NavigationSourceTransfer& transfer,
                              WorkBudget& work) {
    require(std::isfinite(transfer.duration) && transfer.duration > 0,
            NavigationIssue::invalidInput);
    const auto choice = lookup(profile, transfer.movement, work);
    charge(work, choice.durations.size());
    require(std::find(choice.durations.begin(), choice.durations.end(), transfer.duration)
                != choice.durations.end(),
            NavigationIssue::invalidSettings);
    return choice;
}

navigation_detail::CompositionInputStatistics
selectionShape(const NavigationSourceComposition& input, WorkBudget& work) {
    charge(work);
    require(input.ground || input.volume, NavigationIssue::invalidSettings);
    require(input.ports.size() <= input.limits.maximumPorts
                && input.transfers.size() <= input.limits.maximumTransfers,
            NavigationIssue::memoryLimit);
    navigation_detail::CompositionInputStatistics statistics;
    const auto key = [&](std::string_view value) {
        require(!value.empty(), NavigationIssue::invalidSettings);
        require(statistics.movementKeys < input.limits.maximumMovementKeys
                    && value.size() <= input.limits.maximumKeyBytes - statistics.keyBytes,
                NavigationIssue::memoryLimit);
        charge(work);
        charge(work, value.size());
        ++statistics.movementKeys;
        statistics.keyBytes += value.size();
    };
    if (input.ground)
        for (auto value : input.ground->movements)
            key(value);
    if (input.volume)
        for (auto value : input.volume->movements)
            key(value);
    for (const auto& transfer : input.transfers)
        key(transfer.movement);
    return statistics;
}

template <class Result, class Health>
void compose(Result& output,
             const NavigationSourceComposition& input,
             const NavigationConfiguration& profile,
             MovementBody body,
             MovementState initial,
             MovementState terminal,
             SourceRevision revision,
             WorkBudget& work,
             std::pmr::memory_resource& upstream,
             Health&& healthy) {
    const auto started = work.used();
    const auto domains = profile.values().routingDomains;
    const auto shape = navigation_detail::checkComposition(input, work, domains);
    const bool ground =
        input.ground && allowsRoutingDomain(domains, NavigationSourceDomain::ground);
    const bool volume =
        input.volume && allowsRoutingDomain(domains, NavigationSourceDomain::volume);
    const auto transfers = ground && volume ? input.transfers : input.transfers.first(0);
    require(profile.hasMovements(), NavigationIssue::invalidSettings);
    QuotaResource scratch(input.limits.maximumScratchBytes, upstream);
    std::shared_ptr<CompositionRoot> root;
    try {
        root = std::make_shared<CompositionRoot>(input.limits.maximumRetainedBytes, upstream);
        std::pmr::vector<MovementState> groundAnchors(&scratch), volumeAnchors(&scratch);
        std::pmr::vector<MovementChoice> groundChoices(&scratch), volumeChoices(&scratch);
        const auto append = [&](NavigationSourceDomain domain, const MovementState& state) {
            auto& anchors = isGround(domain) ? groundAnchors : volumeAnchors;
            charge(work);
            require(state.position.finite() && state.velocity.finite(),
                    NavigationIssue::invalidInput);
            require(anchors.size() < (std::uint64_t{1} << 62), NavigationIssue::invalidInput);
            const SearchState id{anchors.size()};
            anchors.push_back(state);
            return id;
        };
        const auto initialAnchor = append(input.initialDomain, initial);
        const auto terminalAnchor = append(input.terminalDomain, terminal);
        // P declared ports: O(P) charged projection, O(A) retained IDs for A
        // active ports. Preserve order and all ordinals when transfers are active.
        // A single domain uses no cross-domain links, so no remap table is needed.
        // Child generation, host callbacks and allocator metadata are separate.
        root->ports.reserve(shape.activePorts);
        for (const auto& port : input.ports) {
            if (allowsRoutingDomain(domains, port.domain))
                root->ports.push_back(append(port.domain, port.state));
            else
                charge(work);
        }
        if (ground) {
            root->mesh = input.ground->mesh;
            root->samplers = input.ground->samplers;
            select(input.ground->movements, profile, groundChoices, work);
        }
        if (volume) {
            root->volume = input.volume->volume;
            select(input.volume->movements, profile, volumeChoices, work);
        }
        const auto modelsCurrent = [&] {
            // R referenced keys, M selected entries, K compared bytes:
            // O(R*M*K) charged revalidation, O(1) new storage. Reuses lookup,
            // avoiding a retained version cache. Run after host callbacks and
            // before publication; later model immutability remains required.
            if (ground)
                for (auto key : input.ground->movements)
                    static_cast<void>(lookup(profile, key, work));
            if (volume)
                for (auto key : input.volume->movements)
                    static_cast<void>(lookup(profile, key, work));
            for (const auto& transfer : transfers)
                static_cast<void>(lookup(profile, transfer.movement, work));
            healthy();
        };
        // Resolve/validate every transfer BEFORE invoking a host sampler. Child
        // table counts/IDs are fixed, so sorting cannot alter port identities.
        const bool twoDomains = !groundAnchors.empty() && !volumeAnchors.empty();
        const auto tagged = [&](NavigationSourceDomain domain, SearchState id) {
            const auto slot = twoDomains && !isGround(domain) ? MovementSourceSlot::second
                                                              : MovementSourceSlot::first;
            const auto encoded = JoinedMovementSource::stateId(slot, id);
            sourceStatus(encoded ? SearchSourceStatus::ready : SearchSourceStatus::numericRange);
            return *encoded;
        };
        std::size_t activePort{};
        for (const auto& port : input.ports) {
            charge(work);
            if (allowsRoutingDomain(domains, port.domain)) {
                root->ports[activePort] = tagged(port.domain, root->ports[activePort]);
                ++activePort;
            }
        }
        root->links.reserve(transfers.size());
        for (const auto& transfer : transfers) {
            const auto choice = transferChoice(profile, transfer, work);
            root->links.push_back({root->ports[transfer.from],
                                   root->ports[transfer.target],
                                   choice.model,
                                   transfer.duration});
        }
        // L links: O(L log L) charged ordering, O(L) retained link/index tables.
        // Stable ties use original ordinals through std::sort and a scratch
        // reorder. No unbounded stable_sort buffer. Child sources and physics
        // are separate; standard sorting stack and allocator metadata excluded.
        std::pmr::vector<std::size_t> order(&scratch);
        order.resize(root->links.size());
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](auto a, auto b) {
            charge(work);
            return std::pair{root->links[a].from.value, a}
                   < std::pair{root->links[b].from.value, b};
        });
        std::pmr::vector<MovementSourceLink> sorted(&scratch);
        sorted.reserve(order.size());
        for (const auto index : order) {
            charge(work);
            sorted.push_back(root->links[index]);
        }
        for (std::size_t index = 0; index < sorted.size(); ++index) {
            charge(work);
            root->links[index] = std::move(sorted[index]);
        }
        root->incoming.resize(root->links.size());
        std::iota(root->incoming.begin(), root->incoming.end(), 0);
        std::sort(root->incoming.begin(), root->incoming.end(), [&](auto a, auto b) {
            charge(work);
            return std::pair{root->links[a].target.value, a}
                   < std::pair{root->links[b].target.value, b};
        });
        std::size_t childControls{};
        healthy();
        if (!groundAnchors.empty()) {
            WorkContext context{work, scratch};
            charge(work);
            const auto acquired = root->samplers->acquire(body, context);
            require(!scratch.exhausted(), NavigationIssue::memoryLimit);
            require(!scratch.allocationFailed(), NavigationIssue::allocationFailure);
            require(!work.exhausted(), NavigationIssue::workLimit);
            healthy();
            sourceStatus(acquired.status);
            require(owned(acquired.sampler), NavigationIssue::invalidInput);
            root->sampler = acquired.sampler;
            modelsCurrent();
            auto built = buildGroundMovementSource(*root->mesh,
                                                   *root->sampler,
                                                   groundChoices,
                                                   body,
                                                   input.ground->settings,
                                                   input.ground->limits,
                                                   revision,
                                                   work,
                                                   root->memory,
                                                   groundAnchors);
            require(!root->memory.exhausted(), NavigationIssue::memoryLimit);
            healthy();
            sourceStatus(built.status);
            require(bool(built.source), NavigationIssue::invalidInput);
            childControls += built.statistics.controlBytes;
            if (!twoDomains)
                output.canonicalStateCount = built.source->states().size();
            root->groundSource = std::move(built.source);
        }
        if (!volumeAnchors.empty()) {
            auto built = buildVolumeMovementSource(*root->volume,
                                                   volumeAnchors,
                                                   {0},
                                                   {0},
                                                   input.volume->variants,
                                                   volumeChoices,
                                                   body,
                                                   input.volume->limits,
                                                   revision,
                                                   work,
                                                   root->memory);
            require(!root->memory.exhausted(), NavigationIssue::memoryLimit);
            healthy();
            sourceStatus(built.status);
            require(bool(built.source), NavigationIssue::invalidInput);
            childControls += built.statistics.controlBytes;
            root->volumeSource = std::move(built.source);
        }
        WorkContext context{work, scratch};
        std::optional<MovementSourceView> groundView, volumeView;
        if (root->groundSource)
            groundView.emplace(MovementSourceView{*root->groundSource, {}});
        if (root->volumeSource)
            volumeView.emplace(MovementSourceView{*root->volumeSource,
                                                  input.volume->translation,
                                                  input.volume->rotation,
                                                  input.volume->maximumPositionRoundTripError,
                                                  input.volume->maximumVelocityRoundTripError});
        auto joined = twoDomains
                          ? JoinedMovementSource::buildRevisable(*groundView,
                                                                 *volumeView,
                                                                 root->links,
                                                                 root->incoming,
                                                                 body,
                                                                 revision,
                                                                 context)
                          : JoinedMovementSource::build(
                                groundView ? *groundView : *volumeView, body, revision, context);
        sourceStatus(joined.status);
        require(bool(joined.source), NavigationIssue::invalidInput);
        root->joined.emplace(std::move(*joined.source));
        output.initial = tagged(input.initialDomain, initialAnchor);
        output.terminal = input.initialDomain == input.terminalDomain && initial == terminal
                              ? output.initial
                              : tagged(input.terminalDomain, terminalAnchor);
        const auto from = root->joined->state(output.initial, context);
        const auto to = root->joined->state(output.terminal, context);
        sourceStatus(from.status);
        sourceStatus(to.status);
        require(from.state && to.state, NavigationIssue::invalidInput);
        modelsCurrent();
        output.initialState = *from.state;
        output.terminalState = *to.state;
        require(!work.exhausted(), NavigationIssue::workLimit);
        require(!scratch.exhausted() && !root->memory.exhausted(), NavigationIssue::memoryLimit);
        output.residentBytes = root->memory.resident();
        // Sum of independently measured peaks is a conservative bound; not a
        // simultaneous RSS sample. Host/model and standard controls excluded.
        require(root->memory.peak() <= std::numeric_limits<std::size_t>::max() - scratch.peak(),
                NavigationIssue::memoryLimit);
        output.peakBytes = root->memory.peak() + scratch.peak();
        output.controlBytes = sizeof(CompositionRoot) + sizeof(CompositionLinks) + childControls;
        output.composition = NavigationSourceCompositionStatistics{work.used() - started,
                                                                   root->ports.size(),
                                                                   transfers.size(),
                                                                   root->memory.resident(),
                                                                   root->memory.peak(),
                                                                   scratch.peak()};
        output.ports = root->ports;
        if (profile.values().smoothing && !root->links.empty())
            output.transfers = {root->linkOwner, &root->links};
        output.source = std::shared_ptr<MovementSource>(root, &*root->joined);
    } catch (const std::bad_alloc&) {
        throw navigation_detail::Failure{{scratch.exhausted() || (root && root->memory.exhausted())
                                              ? NavigationIssue::memoryLimit
                                              : NavigationIssue::allocationFailure}};
    }
}
} // namespace
namespace navigation_detail {
CompositionInputStatistics checkComposition(const NavigationSourceComposition& input,
                                            WorkBudget& work,
                                            NavigationRoutingDomains domains) {
    checkEndpoints(input, domains);
    auto statistics = selectionShape(input, work);
    if (input.ground && allowsRoutingDomain(domains, NavigationSourceDomain::ground))
        require(owned(input.ground->mesh) && owned(input.ground->samplers),
                NavigationIssue::invalidSettings);
    if (input.volume && allowsRoutingDomain(domains, NavigationSourceDomain::volume))
        require(owned(input.volume->volume) && !input.volume->variants.empty(),
                NavigationIssue::invalidSettings);
    for (const auto& port : input.ports) {
        charge(work);
        declared(input, port.domain);
        require(port.state.position.finite() && port.state.velocity.finite()
                    && (isGround(port.domain) || !port.state.support),
                NavigationIssue::invalidInput);
        if (allowsRoutingDomain(domains, port.domain))
            ++statistics.activePorts;
    }
    for (const auto& transfer : input.transfers) {
        charge(work);
        require(transfer.from < input.ports.size() && transfer.target < input.ports.size()
                    && std::isfinite(transfer.duration) && transfer.duration > 0,
                NavigationIssue::invalidInput);
        require(input.ports[transfer.from].domain != input.ports[transfer.target].domain,
                NavigationIssue::unsupported);
    }
    return statistics;
}
}
NavigationProblem checkNavigationSourceSelection(const NavigationConfiguration& profile,
                                                 const NavigationSourceComposition& input,
                                                 WorkBudget& work,
                                                 std::pmr::memory_resource& upstream) noexcept {
    QuotaResource scratch(input.limits.maximumScratchBytes, upstream);
    try {
        const auto domains = profile.values().routingDomains;
        checkEndpoints(input, domains);
        static_cast<void>(selectionShape(input, work));
        require(profile.hasMovements(), NavigationIssue::invalidSettings);
        // R role/transfer references, M entries, K compared bytes, D durations:
        // shared selection kernels charge O(R*M*K + R²*D) work. O(R) temporary choices
        // under the explicit scratch quota, zero retained payload. Geometry,
        // models, allocator metadata and the later opening are separate.
        std::pmr::vector<MovementChoice> choices(&scratch);
        if (input.ground && allowsRoutingDomain(domains, NavigationSourceDomain::ground))
            select(input.ground->movements, profile, choices, work);
        choices.clear();
        if (input.volume && allowsRoutingDomain(domains, NavigationSourceDomain::volume))
            select(input.volume->movements, profile, choices, work);
        if (domains == NavigationRoutingDomains::groundAndVolume)
            for (const auto& transfer : input.transfers)
                static_cast<void>(transferChoice(profile, transfer, work));
        require(!work.exhausted(), NavigationIssue::workLimit);
        require(!scratch.exhausted(), NavigationIssue::memoryLimit);
        require(!scratch.allocationFailed(), NavigationIssue::allocationFailure);
        return {};
    } catch (navigation_detail::Failure failure) {
        return failure.problem;
    } catch (const std::bad_alloc&) {
        return {scratch.exhausted() ? NavigationIssue::memoryLimit
                                    : NavigationIssue::allocationFailure};
    } catch (...) {
        return {NavigationIssue::callbackFailure};
    }
}

NavigationBuilder&
NavigationBuilder::composition(const NavigationSourceComposition& input) noexcept {
    if (!configuring())
        return *this;
    composition_ = input;
    ground_.reset();
    volume_.reset();
    source_.reset();
    meshOwner_.reset();
    samplerOwner_.reset();
    volumeOwner_.reset();
    sourceOwner_.reset();
    return *this;
}
NavigationBuilder::PreparedSource
NavigationBuilder::prepareSource(MovementState initial,
                                 MovementState terminal,
                                 SourceRevision revision,
                                 WorkBudget& work,
                                 std::pmr::memory_resource& upstream) const {
    PreparedSource output{};
    output.initialState = initial;
    output.terminalState = terminal;
    if (composition_) {
        require(!movementsSelected_, NavigationIssue::invalidSettings);
        compose(output,
                *composition_,
                *configuration_,
                *body_,
                initial,
                terminal,
                revision,
                work,
                upstream,
                [&] { require(!fault_, NavigationIssue::invalidInput); });
        return output;
    }
    require(allowsRoutingDomain(configuration_->values().routingDomains,
                                ground_ ? NavigationSourceDomain::ground
                                        : NavigationSourceDomain::volume),
            NavigationIssue::unsupported);
    require(movementsSelected_ || configuration_->hasMovements(), NavigationIssue::invalidSettings);
    auto root = std::make_shared<SourceRoot>();
    root->mesh = meshOwner_;
    root->sampler = samplerOwner_;
    root->volume = volumeOwner_;
    const auto choices =
        configuration_->hasMovements() ? configuration_->movementChoices() : choices_;
    if (ground_) {
        const std::array anchors{initial, terminal};
        auto built = buildGroundMovementSource(*ground_->mesh,
                                               *ground_->sampler,
                                               choices,
                                               *body_,
                                               ground_->settings,
                                               ground_->limits,
                                               revision,
                                               work,
                                               upstream,
                                               anchors);
        sourceStatus(built.status);
        require(bool(built.source), NavigationIssue::invalidInput);
        output.residentBytes = built.statistics.residentBytes;
        output.peakBytes = built.statistics.peakBytes;
        output.controlBytes = built.statistics.controlBytes + sizeof(SourceRoot);
        output.canonicalStateCount = built.source->states().size();
        root->source = std::move(built.source);
        output.initial = {0};
        output.terminal = initial == terminal ? SearchState{0} : SearchState{1};
    } else {
        require(volume_.has_value(), NavigationIssue::invalidSettings);
        auto built = buildVolumeMovementSource(*volume_->volume,
                                               initial,
                                               terminal,
                                               volume_->variants,
                                               choices,
                                               *body_,
                                               volume_->limits,
                                               revision,
                                               work,
                                               upstream);
        sourceStatus(built.status);
        require(bool(built.source), NavigationIssue::invalidInput);
        output.residentBytes = built.statistics.residentBytes;
        output.peakBytes = built.statistics.peakBytes;
        output.controlBytes = built.statistics.controlBytes + sizeof(SourceRoot);
        output.initial = built.initialState;
        output.terminal = built.goalState;
        root->source = std::move(built.source);
    }
    output.source = std::shared_ptr<MovementSource>(root, root->source.get());
    return output;
}
} // namespace rgn
