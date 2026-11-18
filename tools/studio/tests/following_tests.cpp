// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/journey.h"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <limits>
#include <set>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::studio;
const RecastGroundBuilder ground;
const SparseVolumeBuilder volume;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
struct Memory final : std::pmr::memory_resource {
    std::size_t live{}, peak{};
    bool refuse{};
    void* do_allocate(std::size_t n, std::size_t a) override {
        if (refuse)
            throw std::bad_alloc();
        auto* value = std::pmr::new_delete_resource()->allocate(n, a);
        live += n;
        peak = std::max(peak, live);
        return value;
    }
    void do_deallocate(void* p, std::size_t n, std::size_t a) override {
        std::pmr::new_delete_resource()->deallocate(p, n, a);
        live -= n;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
PreviewDefinition definition(bool flight, bool open = false) {
    auto d = flight ? defaultVolumePreview() : defaultPreview();
    if (open) {
        d.obstacles.clear();
        if (!flight)
            d.platforms = {*Aabb::fromCorners({0, -1, -2}, {17, -.5, 2})};
    }
    return d;
}
JourneySettings settings(bool flight, bool smooth = true) {
    auto value = flight ? defaultVolumeJourneySettings() : defaultJourneySettings();
    value.following.enabled = true;
    value.smoothing.enabled = smooth;
    return value;
}
PreviewScene scene(PreviewDefinition d) {
    return {std::move(d), {ground, volume}, {100, 1}, *std::pmr::new_delete_resource()};
}
void settle(SceneJourney& journey) {
    for (unsigned i = 0; i < 10000 && journey.phase() == JourneyPhase::planning; ++i)
        journey.step();
}
void ready(SceneJourney& journey) {
    settle(journey);
    if (journey.phase() != JourneyPhase::ready)
        std::fprintf(stderr,
                     "phase=%d cause=%.*s admission=%d movement=%d\n",
                     int(journey.phase()),
                     int(journey.problem().size()),
                     journey.problem().data(),
                     journey.report().following ? int(journey.report().following->status) : -1,
                     journey.report().following ? int(journey.report().following->problem.movement)
                                                : -1);
    require(journey.phase() == JourneyPhase::ready, "followed Studio proposal ready");
}
void finish(SceneJourney& journey) {
    for (unsigned i = 0;
         i < 10000 && journey.phase() != JourneyPhase::arrived
         && journey.phase() != JourneyPhase::stopped && journey.phase() != JourneyPhase::failed;
         ++i)
        journey.step();
}
void actualClearance(const PreviewDefinition& d, const MovementObservation& observed) {
    const auto p = observed.state.position - d.origin;
    for (const auto& part : d.body.parts()) {
        const auto body = *Aabb::fromCorners(p + part.minimum(), p + part.maximum());
        for (const auto& obstacle : d.obstacles)
            require(!obstacle.overlaps(body), "actual observed body clears obstacles");
        if (d.domain == SceneDomain::volume)
            require(d.localBounds.classify(body.minimum()) == PointRelation::inside
                        && d.localBounds.classify(body.maximum()) == PointRelation::inside,
                    "actual observed body stays in known volume");
    }
}
void journeys() {
    struct Case {
        bool flight, open, smooth;
    };
    for (const auto [flight, open, smooth] : std::array<Case, 7>{{{false, false, false},
                                                                  {false, false, true},
                                                                  {false, true, false},
                                                                  {true, false, false},
                                                                  {true, false, true},
                                                                  {true, true, false},
                                                                  {true, true, true}}}) {
        auto d = definition(flight, open);
        if (flight && !open)
            d.origin = {1e9, -1e9, 1e9};
        auto geometry = scene(d);
        auto options = settings(flight, smooth);
        if (!flight && open)
            options.generationDistances[0] = 1.5; // explicit host envelope below physical range 2
        Memory memory;
        {
            SceneJourney journey(geometry, {ground, volume}, options, {1}, memory);
            if (!flight && open) {
                const auto choices = journey.configuration().movements();
                const auto walk =
                    std::find_if(choices.begin(), choices.end(), [](const auto& choice) {
                        return choice.entry->key() == "rgn.walk";
                    });
                require(walk != choices.end() && walk->entry->choice().maximumDistance == 1.5
                            && walk->entry->description()->limits.maximumRange == 2,
                        "generation envelope is explicit and never expands physical capacity");
            }
            const auto initial = journey.view().observation;
            require(journey.plan(), "explicit followed plan");
            ready(journey);
            const auto admission = *journey.report().following;
            require(
                admission.committed && admission.following
                    && admission.following->input == journey.report().proposal->revision
                    && admission.following->configuration
                           == journey.configuration().provenance().effective
                    && (!smooth
                        || admission.following->input == journey.report().smoothing->report.output),
                "admitted last guide after optional smoothing, with provenance");
            require(journey.view().observation.state == initial.state
                        && journey.view().observation.time == initial.time && !initial.owner
                        && !journey.report().policy && !journey.report().command,
                    "adoption has no physical effects or invented commands");
            const auto segments = journey.view().prediction.size();
            std::set<std::size_t> changed;
            std::optional<SourceRevision> owner;
            for (unsigned i = 0; i < 10000 && journey.phase() != JourneyPhase::arrived
                                 && journey.phase() != JourneyPhase::failed;
                 ++i) {
                journey.step();
                const auto report = journey.report();
                const auto observation = journey.view().observation;
                actualClearance(d, observation);
                require(journey.view().prediction.size() == segments,
                        "guide remains a reference, not a policy resimulation");
                if (report.policy && report.policy->targetChanged)
                    changed.insert(report.policy->phase);
                if (report.command && report.policy) {
                    require(report.command->phase == report.policy->phase,
                            "prepared command phase agrees with policy, including transitions");
                    if (report.model == "rgn.jump" || report.model == "rgn.dash")
                        require(!report.policy->targetChanged, "host events remain fixed");
                }
                if (observation.owner) {
                    if (owner)
                        require(owner == observation.owner, "one owner across followed phases");
                    owner = observation.owner;
                    require(report.command && report.command->execution == owner,
                            "command snapshot identifies actual authority");
                }
            }
            const auto terminal = journey.view().observation;
            if (journey.phase() != JourneyPhase::arrived)
                std::fprintf(stderr,
                             "case flight=%d open=%d smooth=%d failed=%.*s\n",
                             flight,
                             open,
                             smooth,
                             int(journey.problem().size()),
                             journey.problem().data());
            require(journey.phase() == JourneyPhase::arrived && !terminal.owner
                        && terminal.state.velocity.length() <= options.execution.velocityTolerance
                        && (terminal.state.position - (d.goal + d.origin)).length()
                               <= options.execution.positionTolerance,
                    "followed body actually arrives and releases, without snapping");
            if ((flight || open) && journey.report().proposal->phases > 1)
                require(!changed.empty(),
                        "eligible continuous route changes real prepared velocities");
            require(journey.report().policy && journey.report().command,
                    "last diagnostics survive terminal retirement");
            if (flight) {
                const auto navigation = journey.navigationUsed();
                const auto command = journey.report().command->sequence;
                for (unsigned tick = 0; tick < 8; ++tick) {
                    journey.step();
                    actualClearance(d, journey.view().observation);
                }
                const auto held = journey.view().observation;
                require(
                    journey.phase() == JourneyPhase::arrived && !held.owner
                        && held.time > terminal.time && held.state.velocity == Vec3{}
                        && (held.state.position - terminal.state.position).length()
                               <= options.execution.positionTolerance
                        && journey.navigationUsed() == navigation
                        && journey.report().command->sequence == command,
                    "real gravity hold settles roundoff after followed arrival without new navigation");
            }
            std::printf(
                "following %s %s smooth=%d changed=%zu phases=%zu nav=%llu host=%llu peak=%zu\n",
                flight ? "Volume" : "Ground",
                open ? "open" : "mixed",
                smooth,
                changed.size(),
                journey.report().proposal->phases,
                static_cast<unsigned long long>(journey.navigationUsed()),
                static_cast<unsigned long long>(journey.physicalUsed()),
                memory.peak);
        }
        require(memory.live == 0, "following payload released with its owner");
    }
}
PreviewDefinition mixedDetour() {
    auto fixture = defaultMixedPreview();
    fixture.obstacles.push_back(*Aabb::fromCorners({7, 2.5, -1}, {9, 5.5, 1}));
    return fixture;
}
JourneySettings mixedFollowing(bool smooth = false) {
    auto options = defaultMixedJourneySettings();
    options.following.enabled = true;
    options.following.settings.lookAheadDistance = 30;
    options.smoothing.enabled = smooth;
    options.smoothing.allowReshape = true;
    options.smoothing.settings.strategy.clear();
    options.smoothing.settings.chain = {std::string(smoothingAlgorithms::gradientDescent),
                                        std::string(smoothingAlgorithms::catmullRom)};
    return options;
}
void mixedJourneys() {
    for (const bool smooth : {false, true}) {
        const auto fixture = mixedDetour();
        const auto options = mixedFollowing(smooth);
        auto geometry = scene(fixture);
        SceneJourney journey(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(journey.plan(), "mixed followed detour starts");
        ready(journey);
        const auto prepared = journey.report();
        require(prepared.following && prepared.following->committed && prepared.following->following
                    && prepared.following->following->input == prepared.proposal->revision
                    && prepared.following->following->configuration
                           == journey.configuration().provenance().effective
                    && (!smooth
                        || (prepared.smoothing && prepared.smoothing->accepted()
                            && prepared.smoothing->report.changed
                            && prepared.smoothing->report.output == prepared.proposal->revision))
                    && !prepared.command && !journey.view().observation.owner,
                "following admits the final guide before physical effects");
        std::optional<SourceRevision> owner;
        std::set<std::size_t> changed;
        std::set<std::size_t> transfers;
        const auto& departure = options.mixed->ports.front();
        const auto& receiving = options.mixed->ports.back();
        const auto near = [&](Vec3 actual, Vec3 local) {
            return (actual - (fixture.origin + local)).length()
                   <= options.execution.positionTolerance;
        };
        bool launched = false, entered = false, landed = false;
        for (unsigned tick = 0; tick < 10000 && journey.phase() != JourneyPhase::arrived; ++tick) {
            journey.step();
            const auto report = journey.report();
            const auto observation = journey.view().observation;
            if (report.execution.issue != ExecutionIssue::none)
                std::fprintf(
                    stderr,
                    "mixed following smooth=%d phase=%zu issue=%d movement=%d refusal=%d\n",
                    smooth,
                    report.command ? report.command->phase : 0,
                    int(report.execution.issue),
                    int(report.execution.movement),
                    int(report.execution.refusal));
            require(report.phase != JourneyPhase::failed
                        && report.execution.issue == ExecutionIssue::none,
                    "mixed following acknowledges every applied command");
            if (observation.owner) {
                if (!owner)
                    owner = observation.owner;
                require(observation.owner == owner && report.command
                            && report.command->execution == owner,
                        "one owner controls all mixed phases");
            }
            if (report.model == "rgn.transfer") {
                require(report.policy && !report.policy->targetChanged,
                        "preference cannot modify a declared transfer");
                transfers.insert(report.command->phase);
            } else if (report.policy && report.policy->targetChanged) {
                require(report.model == "rgn.flight" && report.command
                            && report.command->terminalVelocity.length()
                                   > options.execution.velocityTolerance,
                        "only the authorized airborne junction receives a new speed");
                changed.insert(report.policy->phase);
            }
            const auto& state = observation.state;
            if (near(state.position, departure.airborne))
                launched |= !state.support
                            && (state.velocity - departure.departureVelocity).length()
                                   <= options.execution.velocityTolerance;
            if (near(state.position, receiving.airborne))
                entered |= !state.support
                           && (state.velocity + receiving.departureVelocity).length()
                                  <= options.execution.velocityTolerance;
            if (near(state.position, receiving.supported))
                landed |= state.support == MovementSupport{2} && state.velocity.y == 0;
        }
        const auto end = journey.view().observation;
        require(journey.phase() == JourneyPhase::arrived && owner && !end.owner && !changed.empty()
                    && transfers.size() == 2 && launched && entered && landed
                    && near(end.state.position, fixture.goal)
                    && end.state.support == MovementSupport{2},
                "adaptation reaches the destination with both port states observed");
        std::printf("mixed following smooth=%d changed=%zu phases=%zu time=%.3f\n",
                    smooth,
                    changed.size(),
                    prepared.proposal->phases,
                    end.time);
    }
}
void mixedPermissions() {
    auto geometry = scene(mixedDetour());
    auto options = mixedFollowing();
    options.following.models.clear();
    SceneJourney journey(
        geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
    const auto& resolved = journey.configuration();
    const auto navigation = resolved.withoutMovementSelection();
    require(resolved.hasMovements() && resolved.movementRequestPolicy()
                && !navigation.hasMovements() && !navigation.movementRequestPolicy()
                && !navigation.movementProvenance()
                && navigation.provenance().effective == resolved.provenance().effective
                && navigation.values().following->weights.data()
                       == resolved.values().following->weights.data(),
            "the advanced source preserves resolved following without copying its table");
    require(journey.plan(), "fixed mixed guide starts");
    ready(journey);
    const auto revision = journey.report().proposal->revision;
    auto unsafe = options;
    unsafe.following.models.emplace_back("rgn.transfer");
    require(!journey.requestEdit(geometry.definition(), unsafe)
                && journey.editReport().issue == EditIssue::settings
                && journey.report().proposal->revision == revision,
            "a transfer grant is rejected before replacing the current guide");
    for (unsigned tick = 0; tick < 10000 && journey.phase() != JourneyPhase::arrived; ++tick) {
        journey.step();
        require(journey.phase() != JourneyPhase::failed
                    && (!journey.report().policy || !journey.report().policy->targetChanged),
                "an empty permission leaves every junction fixed");
    }
    require(journey.phase() == JourneyPhase::arrived, "the fixed guide remains executable");
}
void mixedRefusals() {
    auto geometry = scene(mixedDetour());
    for (const bool quota : {true, false}) {
        auto options = mixedFollowing();
        if (quota)
            options.following.maximumPolicyBytes = 0;
        else {
            // Admit the approach and takeoff before the first costly flight phase.
            options.following.settings.maximumPhaseCost = 3;
            options.volume->movement.objective.fixedCost = 2;
        }
        SceneJourney journey(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(journey.plan(), "bounded mixed guide starts");
        if (quota) {
            settle(journey);
            const auto report = journey.report();
            require(report.phase == JourneyPhase::failed && report.following
                        && !report.following->committed
                        && report.following->problem.movement == MovementStatus::memoryLimit
                        && !report.command && !journey.view().observation.owner,
                    "policy quota refusal precedes every physical effect");
        } else {
            ready(journey);
            finish(journey);
            const auto report = journey.report();
            require(report.phase == JourneyPhase::stopped && report.policy
                        && report.policy->status == MovementStatus::refused
                        && report.execution.refusal == MovementRefusal::capability
                        && journey.view().observation.time > 0 && !journey.view().observation.owner
                        && journey.view().observation.state.velocity == Vec3{},
                    "a physically inadmissible phase yields a bounded observed stop");
        }
    }
}
void mixedEdits() {
    auto geometry = scene(mixedDetour());
    auto options = mixedFollowing();
    SceneJourney journey(
        geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "mixed guide before editing");
    ready(journey);
    const auto old = *journey.report().following->following;
    const auto before = journey.view().observation;
    options.following.models.clear();
    require(journey.requestEdit(geometry.definition(), options), "mixed profile edit is queued");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::published
                && journey.phase() == JourneyPhase::idle && !journey.report().following
                && !journey.report().proposal,
            "publication retires the old policy and guide");
    journey.play();
    journey.frame(options.physicalStep);
    require(journey.view().observation.state == before.state
                && journey.view().observation.time == before.time && !journey.report().command,
            "the invalidated policy cannot issue a command");
    require(journey.plan(), "new policy from published profile");
    ready(journey);
    const auto next = *journey.report().following->following;
    require(next.input != old.input && next.configuration != old.configuration,
            "new plan and new policy share the published revision");
}
void permissions() {
    // No numerical snap/epsilon when the host generates exactly at its physical
    // range. The known boundary corpus must preserve an explicit refusal and
    // physically stop; that does not qualify such a route for guaranteed arrival.
    {
        auto geometry = scene(definition(false, true));
        SceneJourney boundary(geometry,
                              {ground, volume},
                              settings(false, false),
                              {1},
                              *std::pmr::new_delete_resource());
        require(boundary.plan(), "exact-cap boundary plan");
        ready(boundary);
        finish(boundary);
        require(boundary.phase() == JourneyPhase::stopped && !boundary.view().observation.owner
                    && boundary.view().observation.state.velocity == Vec3{}
                    && boundary.report().policy
                    && boundary.report().policy->status == MovementStatus::refused
                    && boundary.report().execution.refusal == MovementRefusal::range,
                "range boundary refusal remains explicit and authority resolves by real braking");
    }
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight, true));
        auto options = settings(flight, false);
        options.following.models.clear();
        SceneJourney fixed(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(fixed.plan(), "fixed-profile plan");
        ready(fixed);
        for (unsigned i = 0; i < 10000 && fixed.phase() != JourneyPhase::arrived
                             && fixed.phase() != JourneyPhase::failed;
             ++i) {
            fixed.step();
            require(!fixed.report().policy || !fixed.report().policy->targetChanged,
                    "empty host permission cannot modify a phase");
        }
        require(fixed.phase() == JourneyPhase::arrived, "fixed guide still executes");
        options = settings(flight);
        options.following.enabled = false;
        SceneJourney plain(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(plain.plan(), "explicitly disabled plan");
        ready(plain);
        require(!plain.report().following && !plain.configuration().values().following,
                "disabled stage bypassed honestly");
        finish(plain);
        require(plain.phase() == JourneyPhase::arrived && !plain.report().policy,
                "legacy execution remains available");
        options = settings(flight);
        options.following.settings.strategy = "host.absent";
        SceneJourney missing(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(missing.plan(), "unknown-strategy search starts");
        settle(missing);
        require(missing.phase() == JourneyPhase::failed && missing.report().following
                    && !missing.report().following->committed
                    && missing.report().following->problem.movement == MovementStatus::unsupported
                    && !missing.view().observation.owner && missing.view().observation.time == 0,
                "unknown following refuses without fallback or actuation");
    }
}
void authority() {
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight, true));
        SceneJourney journey(geometry,
                             {ground, volume},
                             settings(flight, false),
                             {1},
                             *std::pmr::new_delete_resource());
        require(journey.plan(), "stop plan");
        ready(journey);
        for (unsigned i = 0; i < 10000; ++i) {
            journey.step();
            if (journey.view().observation.owner
                && journey.view().observation.state.velocity.length() > 0)
                break;
        }
        const auto moving = journey.view().observation;
        require(moving.owner && !journey.plan(), "engaged authority cannot be overwritten");
        const auto used = journey.navigationUsed();
        journey.pause();
        for (unsigned i = 0; i < 10; ++i) {
            journey.frame(1);
            static_cast<void>(journey.report());
            static_cast<void>(journey.view());
        }
        require(journey.view().observation.state == moving.state
                    && journey.navigationUsed() == used,
                "pause and inspection do not reevaluate policy or run physics");
        journey.interrupt();
        require(journey.phase() == JourneyPhase::stopping
                    && journey.view().observation.owner == moving.owner,
                "stop request is not completion");
        finish(journey);
        require(journey.phase() == JourneyPhase::stopped && !journey.view().observation.owner
                    && journey.view().observation.state.velocity == Vec3{}
                    && journey.view().observation.time > moving.time,
                "physical braking completes before release");
        require(journey.report().following && journey.report().policy,
                "diagnostics survive observed stop");
    }
}
void edits() {
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight, true));
        auto options = settings(flight, false);
        SceneJourney journey(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        options.following.weights[0] = .9;
        require(journey.configuration().values().following->weights.front() == 1,
                "resolved weights own immutable storage");
        require(journey.plan(), "edit plan");
        ready(journey);
        const auto old = journey.report();
        auto bad = options;
        bad.generationDistances[0] = bad.walk.limits.maximumRange + 1;
        require(!journey.requestEdit(geometry.definition(), bad),
                "generation envelope outside physical capacity is refused before publication");
        bad = options;
        bad.following.models = {flight ? "rgn.walk" : "rgn.flight"};
        require(!journey.requestEdit(geometry.definition(), bad)
                    && journey.report().following->following->input
                           == old.following->following->input,
                "foreign permission rejected before draft copy, old route preserved");
        for (unsigned i = 0; i < 10000 && !journey.view().observation.owner; ++i)
            journey.step();
        const auto held = journey.view().observation;
        options.following.enabled = false;
        require(journey.requestEdit(geometry.definition(), options), "disabled edit queued");
        journey.frame(0);
        for (unsigned i = 0; i < 10000 && journey.editReport().phase == EditPhase::waitingForStop;
             ++i)
            journey.step();
        require(journey.editReport().phase == EditPhase::published
                    && journey.phase() == JourneyPhase::idle && !journey.view().observation.owner
                    && !journey.report().following && !journey.report().policy
                    && !journey.report().command,
                "edit publishes after stop and clears all attempt snapshots");
        require(journey.view().observation.time >= held.time && journey.plan(),
                "replan explicit from stopped body");
        ready(journey);
        require(!journey.report().following, "published disable actually bypasses follow");
        finish(journey);
        require(journey.phase() == JourneyPhase::arrived, "edited route still arrives");
        options.following.enabled = true;
        require(journey.requestEdit(geometry.definition(), options), "reenable edit queued");
        journey.frame(0);
        require(journey.editReport().phase == EditPhase::published && journey.plan(true),
                "reenable builds registry before publication");
        ready(journey);
        require(journey.report().following->following->configuration
                    != old.following->following->configuration,
                "new attempt binds new configuration and permission epochs");
    }
}
void resources() {
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight, true));
        auto options = settings(flight, false);
        Memory memory;
        auto scarce = options;
        scarce.following.maximumPolicyBytes = 0;
        {
            SceneJourney journey(geometry, {ground, volume}, scarce, {1}, memory);
            require(journey.plan(), "policy cap search starts");
            settle(journey);
            require(
                journey.phase() == JourneyPhase::failed && journey.report().following
                    && !journey.report().following->committed
                    && journey.report().following->problem.movement == MovementStatus::memoryLimit
                    && !journey.view().observation.owner && journey.view().observation.time == 0,
                "zero policy bytes refuses before physical effects");
        }
        require(memory.live == 0, "failed admission releases PMR payload");
        scarce = options;
        if (flight)
            scarce.volume->generationDistance = 0;
        else
            scarce.generationDistances.fill(0.);
        {
            SceneJourney zero(geometry, {ground, volume}, scarce, {1}, memory);
            require(zero.plan(), "literal zero generation cap admits a bounded search");
            settle(zero);
            require(zero.phase() == JourneyPhase::failed
                        && zero.searchReport().status == SearchStatus::noPath
                        && !zero.report().following && zero.view().observation.time == 0
                        && !zero.view().observation.owner,
                    "zero generation is never replaced by the inherited physical range");
        }
        require(memory.live == 0, "zero-generation refusal releases payload");
        scarce = options;
        scarce.profile.maximumFollowingBytes = 0;
        bool refused{};
        try {
            SceneJourney journey(geometry, {ground, volume}, scarce, {1}, memory);
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        require(refused && memory.live == 0,
                "zero resolved-weight bytes refuses without retained payload");
        memory.refuse = true;
        refused = false;
        try {
            SceneJourney journey(geometry, {ground, volume}, options, {1}, memory);
        } catch (const std::bad_alloc&) {
            refused = true;
        }
        require(refused && memory.live == 0, "setup allocation failure is explicit and leak free");
        memory.refuse = false;
        SceneJourney first(geometry, {ground, volume}, options, {1}, memory);
        SceneJourney second(geometry, {ground, volume}, options, {2}, memory);
        require(first.plan() && second.plan(), "isolated profiles start");
        ready(first);
        ready(second);
        const auto other = second.view().observation;
        first.step();
        require(second.view().observation.state == other.state
                    && second.view().observation.time == other.time && !second.report().policy
                    && !second.report().command,
                "shared scene never shares agent history or physical authority");
    }
}
void profile(bool flight, unsigned count) {
    require(count > 0, "positive explicit profile count");
    std::uint64_t navigation{}, physical{}, ticks{}, phases{}, changed{};
    std::size_t peak{};
    for (unsigned trial = 0; trial < count; ++trial) {
        Memory memory;
        {
            // Include real scene/profile construction in this development load.
            // No test-suite clearance oracle: the host/kernel validate physics.
            auto d = flight ? defaultVolumePreview() : defaultPreview();
            PreviewScene geometry(d, {ground, volume}, {100, 1}, memory);
            const auto options = settings(flight);
            SceneJourney journey(geometry, {ground, volume}, options, {1}, memory);
            require(journey.plan(), "profile explicit plan");
            ready(journey);
            require(journey.report().following && journey.report().following->committed,
                    "profile uses the admitted following pipeline");
            std::optional<std::size_t> prepared;
            for (unsigned i = 0; i < 10000 && journey.phase() != JourneyPhase::arrived
                                 && journey.phase() != JourneyPhase::failed;
                 ++i) {
                const auto before = journey.view().observation.time;
                journey.step();
                const auto report = journey.report();
                ticks += journey.view().observation.time > before;
                if (report.policy && prepared != report.policy->phase) {
                    prepared = report.policy->phase;
                    ++phases;
                    changed += report.policy->targetChanged;
                }
            }
            const auto arrived = journey.view().observation;
            require(journey.phase() == JourneyPhase::arrived && !arrived.owner
                        && (arrived.state.position - (d.goal + d.origin)).length()
                               <= options.execution.positionTolerance
                        && arrived.state.velocity.length() <= options.execution.velocityTolerance,
                    "profile counts only observed arrival with released authority");
            if (flight) {
                for (unsigned i = 0; i < 8; ++i) {
                    const auto before = journey.view().observation.time;
                    journey.step();
                    const auto actual = journey.view().observation;
                    require(journey.phase() == JourneyPhase::arrived && actual.time > before
                                && !actual.owner
                                && (actual.state.position - arrived.state.position).length()
                                       <= options.execution.positionTolerance
                                && actual.state.velocity.length()
                                       <= options.execution.velocityTolerance,
                            "profile retains real bounded gravity hold");
                    ++ticks;
                }
            }
            navigation += journey.navigationUsed();
            physical += journey.physicalUsed();
            peak = std::max(peak, memory.peak);
        }
        require(memory.live == 0, "profile releases scene and per-journey PMR");
    }
    std::printf(
        "following profile domain=%s trials=%u navigation=%llu physical=%llu ticks=%llu phases=%llu changed=%llu peak_pmr=%zu\n",
        flight ? "volume" : "ground",
        count,
        static_cast<unsigned long long>(navigation),
        static_cast<unsigned long long>(physical),
        static_cast<unsigned long long>(ticks),
        static_cast<unsigned long long>(phases),
        static_cast<unsigned long long>(changed),
        peak);
}

SourceRevision disturbJourney(SceneJourney& journey, bool boundary, std::string_view model = {}) {
    require(journey.plan(), "prepare a route with opted-in recovery");
    ready(journey);
    for (unsigned tick = 0; tick < 1000 && journey.phase() != JourneyPhase::failed; ++tick) {
        journey.step();
        const auto report = journey.report();
        const auto before = journey.view().observation;
        if (!before.owner || !report.command || report.command->kind != MovementCommandKind::advance
            || report.command->phaseFinal != boundary || (!model.empty() && report.model != model))
            continue;
        const Vec3 impulse{0, 0, boundary ? .015625 : .25};
        require(journey.disturb(impulse), "inject an explicit physical impulse in Studio");
        const auto after = journey.view().observation;
        require(after.owner == before.owner && after.version == before.version + 1
                    && after.state.position == before.state.position
                    && after.state.velocity == before.state.velocity + impulse,
                "the impulse changes the physical observation under the same owner");
        return *before.owner;
    }
    throw std::runtime_error("Could not reach the requested Studio phase boundary");
}

JourneySettings mixedRecoverySettings() {
    auto options = mixedFollowing();
    options.resumeAfterDeviation = true;
    options.following.settings.maximumRecoveryPhases = 2;
    return options;
}

void mixedRecovery(bool boundary) {
    const auto fixture = mixedDetour();
    auto geometry = scene(fixture);
    const auto options = mixedRecoverySettings();
    SceneJourney journey(
        geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
    const auto original = disturbJourney(journey, boundary, "rgn.flight");
    auto navigation = journey.navigationUsed();
    auto physical = journey.physicalUsed();
    const auto& receiving = options.mixed->ports.back();
    bool sawBrake = false, sawSearch = false, newOwner = false, sawPort = false;
    for (unsigned tick = 0;
         tick < 10000 && journey.phase() != JourneyPhase::arrived
         && journey.phase() != JourneyPhase::failed && journey.phase() != JourneyPhase::stopped;
         ++tick) {
        journey.step();
        const auto report = journey.report();
        const auto observation = journey.view().observation;
        require(report.recovery && report.navigationWork >= navigation
                    && report.physicalWork >= physical,
                "mixed recovery preserves both cumulative grants");
        navigation = report.navigationWork;
        physical = report.physicalWork;
        sawBrake |= report.recovery->phase == JourneyRecoveryPhase::braking;
        sawSearch |= report.recovery->phase == JourneyRecoveryPhase::replanning;
        if (observation.owner && observation.owner != original) {
            newOwner = true;
            require(sawBrake && sawSearch && report.recovery->stop && !report.recovery->stop->owner
                        && !report.recovery->stop->state.support
                        && report.recovery->stop->state.velocity == Vec3{},
                    "new mixed execution requires the observed airborne stop");
        }
        const auto& state = observation.state;
        sawPort |= !state.support
                   && (state.position - (fixture.origin + receiving.airborne)).length()
                          <= options.execution.positionTolerance
                   && (state.velocity + receiving.departureVelocity).length()
                          <= options.execution.velocityTolerance;
    }
    const auto report = journey.report();
    const auto observation = journey.view().observation;
    if (report.phase != JourneyPhase::arrived)
        std::fprintf(stderr,
                     "mixed recovery boundary=%d phase=%d recovery=%d issue=%d movement=%d "
                     "source=%d search=%d cause=%.*s\n",
                     boundary,
                     int(report.phase),
                     int(report.recovery->phase),
                     int(report.execution.issue),
                     int(report.execution.movement),
                     int(report.source),
                     int(report.search.status),
                     int(report.problem.size()),
                     report.problem.data());
    require(report.phase == JourneyPhase::arrived && report.recovery
                && report.recovery->phase == JourneyRecoveryPhase::arrived && sawPort
                && !observation.owner && observation.state.support == MovementSupport{2}
                && (observation.state.position - (fixture.origin + fixture.goal)).length()
                       <= options.execution.positionTolerance,
            "mixed recovery reaches the original goal through the receiving port");
    require(boundary ? report.recovery->connections == 1 && !sawBrake && !sawSearch && !newOwner
                     : report.recovery->connections == 0 && sawBrake && sawSearch && newOwner,
            "boundary deviation reconnects while mid-phase deviation stops and replans");
}

void mixedRecoveryCancellation() {
    auto geometry = scene(mixedDetour());
    const auto options = mixedRecoverySettings();
    SceneJourney journey(
        geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
    const auto owner = disturbJourney(journey, false, "rgn.flight");
    journey.step();
    require(journey.phase() == JourneyPhase::stopping, "airborne deviation requests braking");
    journey.step();
    require(journey.phase() == JourneyPhase::stopping && journey.view().observation.owner == owner
                && !journey.report().recovery->stop,
            "an unresolved interrupt retains the first authority");
    journey.interrupt();
    finish(journey);
    require(journey.phase() == JourneyPhase::stopped && !journey.view().observation.owner
                && journey.view().observation.state.velocity == Vec3{}
                && journey.report().recovery->phase == JourneyRecoveryPhase::cancelled
                && !journey.report().recovery->stop,
            "cancellation releases the aircraft after braking and suppresses replanning");
}

void mixedRecoveryLanding() {
    const auto fixture = defaultMixedPreview();
    auto geometry = scene(fixture);
    const auto options = mixedRecoverySettings();
    SceneJourney journey(
        geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "mixed landing guide starts");
    ready(journey);
    for (unsigned tick = 0; tick < 256; ++tick) {
        journey.step();
        const auto report = journey.report();
        if (report.model == "rgn.transfer" && report.command && !report.command->phaseFinal
            && report.command->terminalVelocity == Vec3{})
            break;
    }
    const auto landing = journey.report();
    const auto before = journey.view().observation;
    require(landing.model == "rgn.transfer" && landing.command && !landing.command->phaseFinal
                && landing.command->terminalVelocity == Vec3{} && before.owner
                && !before.state.support && before.state.velocity.y < 0
                && journey.disturb({0, 0, .25}),
            "disturb the committed descent before its terminal contact");
    finish(journey);
    const auto report = journey.report();
    const auto observation = journey.view().observation;
    require(report.recovery && report.recovery->stop && !report.recovery->stop->owner
                && !report.recovery->stop->state.support
                && report.recovery->stop->state.velocity == Vec3{}
                && report.recovery->stop->state.position.z > before.state.position.z,
            "brake from the disturbed observation before considering a new landing");
    require(report.phase == JourneyPhase::arrived && !observation.owner
                && observation.state.support == MovementSupport{2}
                && (observation.state.position - (fixture.origin + fixture.goal)).length()
                       <= options.execution.positionTolerance,
            "the replanned descent reaches the same supported goal");
}

void recoveryJourneys(bool flight) {
    for (const bool boundary : {true, false}) {
        auto d = definition(flight, true);
        auto geometry = scene(d);
        auto options = settings(flight, false);
        options.resumeAfterDeviation = true;
        options.following.settings.maximumRecoveryPhases = 2;
        if (flight)
            options.volume->generationDistance = 9;
        else
            options.generationDistances[0] = 1.5;
        Memory memory;
        {
            SceneJourney journey(geometry, {ground, volume}, options, {1}, memory);
            const auto original = disturbJourney(journey, boundary);
            bool otherOwner = false, sawBrake = false, sawSearch = false;
            auto previousNavigation = journey.navigationUsed(),
                 previousPhysical = journey.physicalUsed();
            for (unsigned tick = 0; tick < 10000 && journey.phase() != JourneyPhase::arrived
                                    && journey.phase() != JourneyPhase::failed
                                    && journey.phase() != JourneyPhase::stopped;
                 ++tick) {
                journey.step();
                const auto observation = journey.view().observation;
                const auto report = journey.report();
                actualClearance(d, observation);
                require(report.recovery && report.navigationWork >= previousNavigation
                            && report.physicalWork >= previousPhysical,
                        "automatic recovery never resets either cumulative grant");
                previousNavigation = report.navigationWork;
                previousPhysical = report.physicalWork;
                sawBrake |= report.recovery->phase == JourneyRecoveryPhase::braking;
                sawSearch |= report.recovery->phase == JourneyRecoveryPhase::replanning;
                if (observation.owner && observation.owner != original) {
                    otherOwner = true;
                    require(sawBrake && sawSearch && report.recovery->stop
                                && !report.recovery->stop->owner,
                            "the new owner follows the observed stop and a new search");
                }
            }
            const auto report = journey.report();
            const auto observed = journey.view().observation;
            if (report.phase != JourneyPhase::arrived)
                std::fprintf(
                    stderr,
                    "recovery flight=%d boundary=%d phase=%d recovery=%d issue=%d movement=%d cause=%.*s\n",
                    flight,
                    boundary,
                    int(report.phase),
                    int(report.recovery->phase),
                    int(report.execution.issue),
                    int(report.execution.movement),
                    int(report.problem.size()),
                    report.problem.data());
            require(report.phase == JourneyPhase::arrived
                        && report.recovery->phase == JourneyRecoveryPhase::arrived
                        && !observed.owner
                        && (observed.state.position - (d.goal + d.origin)).length()
                               <= options.execution.positionTolerance,
                    "the physically perturbed body arrives at the original destination");
            require(
                boundary
                    ? report.recovery->connections == 1 && !otherOwner && !sawBrake && !sawSearch
                    : otherOwner && sawBrake && sawSearch && report.recovery->stop.has_value(),
                "the phase boundary reconnects while the mid-phase deviation replans after braking");
            std::printf(
                "studio-recovery domain=%s boundary=%d navigation=%llu physical=%llu peak=%zu\n",
                flight ? "volume" : "ground",
                boundary,
                static_cast<unsigned long long>(report.navigationWork),
                static_cast<unsigned long long>(report.physicalWork),
                memory.peak);
        }
        require(memory.live == 0, "all counted recovery allocations retire");
    }
}

void recoveryCancellation() {
    auto d = definition(false, true);
    auto geometry = scene(d);
    auto options = settings(false, false);
    options.resumeAfterDeviation = true;
    SceneJourney journey(
        geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
    const auto original = disturbJourney(journey, false);
    journey.step();
    require(journey.phase() == JourneyPhase::stopping, "the deviation requests physical braking");
    journey.step();
    require(journey.phase() == JourneyPhase::stopping
                && journey.view().observation.owner == original
                && journey.report().command->kind == MovementCommandKind::interrupt
                && !journey.report().recovery->stop,
            "the unknown interrupt receipt retains the owner and cannot authorize planning");
    journey.interrupt();
    finish(journey);
    require(journey.phase() == JourneyPhase::stopped && !journey.view().observation.owner
                && journey.report().recovery->phase == JourneyRecoveryPhase::cancelled
                && !journey.report().recovery->stop,
            "explicit cancellation during braking suppresses the automatic restart");
    require(journey.plan(true), "an explicit new destination is still accepted after release");
    ready(journey);
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived
                && (journey.view().observation.state.position - (d.spawn + d.origin)).length()
                       <= options.execution.positionTolerance,
            "the explicit replacement intent owns the destination after cancellation");
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 4 && std::string_view(argv[1]) == "profile") {
            const std::string_view domain = argv[2], value = argv[3];
            require(domain == "ground" || domain == "volume", "known profile domain");
            unsigned count{};
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), count);
            require(parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size(),
                    "profile count syntax and range");
            profile(domain == "volume", count);
            return 0;
        }
        require(argc == 2, "one following category");
        const std::string_view name = argv[1];
        if (name == "journeys")
            journeys();
        else if (name == "permissions")
            permissions();
        else if (name == "authority")
            authority();
        else if (name == "edits")
            edits();
        else if (name == "resources")
            resources();
        else if (name == "recovery-ground")
            recoveryJourneys(false);
        else if (name == "recovery-volume")
            recoveryJourneys(true);
        else if (name == "recovery-cancellation")
            recoveryCancellation();
        else if (name == "mixed-journeys")
            mixedJourneys();
        else if (name == "mixed-permissions")
            mixedPermissions();
        else if (name == "mixed-refusals")
            mixedRefusals();
        else if (name == "mixed-edits")
            mixedEdits();
        else if (name == "mixed-recovery-local")
            mixedRecovery(true);
        else if (name == "mixed-recovery-replan")
            mixedRecovery(false);
        else if (name == "mixed-recovery-cancellation")
            mixedRecoveryCancellation();
        else if (name == "mixed-recovery-landing")
            mixedRecoveryLanding();
        else
            return 2;
        std::printf("Studio following %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Studio following: %s\n", e.what());
        return 1;
    }
}
