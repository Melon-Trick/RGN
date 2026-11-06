// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/journey.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <set>
#include <stdexcept>

namespace {
using namespace rgn;
using namespace rgn::studio;
const RecastGroundBuilder ground;
const SparseVolumeBuilder volume;
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
struct Memory final : std::pmr::memory_resource {
    std::size_t live{}, peak{};
    std::function<bool()> refuse;
    void* do_allocate(std::size_t n, std::size_t a) override {
        if (refuse && refuse())
            throw std::bad_alloc();
        auto* p = std::pmr::new_delete_resource()->allocate(n, a);
        live += n;
        peak = std::max(peak, live);
        return p;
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
JourneySettings settings(bool flight, bool open = false) {
    auto value = flight ? defaultVolumeJourneySettings() : defaultJourneySettings();
    if (!flight && open)
        value.walk.limits.maximumRange = 20;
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
                     "phase=%d cause=%.*s smooth=%d\n",
                     int(journey.phase()),
                     int(journey.problem().size()),
                     journey.problem().data(),
                     journey.report().smoothing ? int(journey.report().smoothing->report.status)
                                                : -1);
    require(journey.phase() == JourneyPhase::ready, "Studio physical proposal ready");
}
void finish(SceneJourney& journey) {
    for (unsigned i = 0;
         i < 10000 && journey.phase() != JourneyPhase::arrived
         && journey.phase() != JourneyPhase::stopped && journey.phase() != JourneyPhase::failed;
         ++i)
        journey.step();
}
void journeys() {
    for (bool flight : {false, true})
        for (bool open : {false, true}) {
            auto d = definition(flight, open);
            auto options = settings(flight, open);
            if (flight && !open)
                d.origin = {1e9, -1e9, 1e9};
            auto geometry = scene(d);
            Memory memory;
            {
                SceneJourney journey(geometry, {ground, volume}, options, {1}, memory);
                const auto initial = journey.view().observation;
                require(journey.plan(), "explicit plan");
                ready(journey);
                const auto report = journey.report();
                require(report.smoothing && report.smoothing->accepted()
                            && report.smoothing->problem.issue == NavigationIssue::none
                            && report.smoothing->report.configuration
                                   == journey.configuration().provenance().effective,
                        "profile consumed by owner and published");
                require(report.proposal
                            && report.proposal->revision == report.smoothing->report.output
                            && report.proposal->revision != report.search.revision
                            && report.proposal->cost <= report.search.cost
                            && report.proposal->phases <= report.search.pathSize - 1,
                        "canonical and transformed reports distinct");
                require(journey.view().prediction.size()
                                == report.proposal->phases * options.previewSamplesPerAction
                            && journey.view().observation.state == initial.state
                            && journey.view().observation.time == initial.time,
                        "inspected output equals preview, planning has no effects");
                if (!flight && open)
                    require(report.smoothing->report.changed
                                && report.proposal->phases < report.search.pathSize - 1,
                            "real composed walking shortcut removes artificial stops");
                if (!flight && !open) {
                    std::set<std::size_t> models;
                    for (const auto& segment : journey.view().prediction)
                        models.insert(segment.model);
                    require(models == std::set<std::size_t>{0, 1, 2},
                            "nonpermitted jump/dash remain in the physically prepared mixed path");
                }
                std::optional<SourceRevision> owner;
                for (unsigned i = 0; i < 10000 && journey.phase() != JourneyPhase::arrived
                                     && journey.phase() != JourneyPhase::failed;
                     ++i) {
                    journey.step();
                    const auto observed = journey.view().observation;
                    if (observed.owner) {
                        if (owner)
                            require(owner == observed.owner,
                                    "one authority across smoothed phases");
                        else
                            owner = observed.owner;
                    } else
                        require(journey.phase() == JourneyPhase::arrived,
                                "no intermediate release/reacquire");
                    if (flight) {
                        const auto p = observed.state.position - d.origin;
                        for (const auto& part : d.body.parts()) {
                            const auto body =
                                *Aabb::fromCorners(p + part.minimum(), p + part.maximum());
                            require(d.localBounds.classify(body.minimum()) == PointRelation::inside
                                        && d.localBounds.classify(body.maximum())
                                               == PointRelation::inside,
                                    "actual whole body in known domain");
                            for (const auto& obstacle : d.obstacles)
                                require(!body.overlaps(obstacle),
                                        "actual whole body avoids obstacles");
                        }
                    }
                }
                const auto actual = journey.view().observation;
                require(journey.phase() == JourneyPhase::arrived && owner && !actual.owner
                            && actual.time > initial.time
                            && (actual.state.position - (d.goal + d.origin)).length()
                                   <= options.execution.positionTolerance
                            && actual.state.velocity.length()
                                   <= options.execution.velocityTolerance,
                        "independent force integration reaches observed arrival");
                require(journey.report().proposal->revision == report.proposal->revision,
                        "execution never rewrites proposal provenance");
            }
            require(memory.live == 0, "route and profiles release PMR payload");
        }
}
void permissions() {
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight));
        for (unsigned variant = 0; variant < 6; ++variant) {
            auto options = settings(flight);
            options.smoothing.enabled = variant != 5;
            if (variant == 0)
                options.smoothing.models = {"host.unknown"};
            if (variant == 1)
                options.smoothing.models = {flight ? "rgn.walk" : "rgn.flight"};
            if (variant == 2)
                options.smoothing.models.push_back(options.smoothing.models.front());
            if (variant == 3)
                options.smoothing.settings.maximumModels = 0;
            if (variant >= 4)
                options.smoothing.settings.maximumSpan = 1;
            Memory memory;
            bool rejected = false;
            try {
                SceneJourney invalid(geometry, {ground, volume}, options, {1}, memory);
            } catch (const std::invalid_argument&) {
                rejected = true;
            }
            require(rejected && memory.live == 0,
                    "invalid permission/configuration rejected, including disabled masked stage");
        }
        auto options = settings(flight);
        options.smoothing.models.clear();
        SceneJourney none(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(none.plan(), "empty authorization plan");
        ready(none);
        const auto empty = none.report();
        require(empty.smoothing && empty.smoothing->accepted() && !empty.smoothing->report.changed
                    && empty.smoothing->report.statistics.attempts == 0
                    && empty.proposal->phases == empty.search.pathSize - 1,
                "no implicit model authorization");
        options = settings(flight);
        options.smoothing.enabled = false;
        SceneJourney disabled(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(disabled.plan(), "disabled stage plan");
        ready(disabled);
        const auto plain = disabled.report();
        require(!plain.smoothing && !disabled.configuration().values().smoothing
                    && plain.proposal->revision == plain.search.revision,
                "explicitly disabled stage bypasses service honestly");
        options = settings(flight);
        options.smoothing.settings.strategy = "host.absent";
        SceneJourney unknown(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(unknown.plan(), "unknown-stage search starts");
        settle(unknown);
        require(unknown.phase() == JourneyPhase::failed
                    && unknown.report().search.status == SearchStatus::found
                    && unknown.report().smoothing && !unknown.report().smoothing->accepted()
                    && unknown.report().smoothing->report.status == MovementStatus::unsupported
                    && unknown.view().observation.time == 0 && !unknown.view().observation.owner,
                "unknown smoothing has no silent fallback or effects");
    }
}
void authority() {
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight));
        SceneJourney journey(
            geometry, {ground, volume}, settings(flight), {1}, *std::pmr::new_delete_resource());
        require(journey.plan(), "interruption plan");
        ready(journey);
        const auto prepared = journey.report();
        for (unsigned i = 0; i < 10000; ++i) {
            journey.step();
            const auto o = journey.view().observation;
            if (o.owner && (flight ? o.state.velocity.length() > 0 : !o.state.support))
                break;
        }
        const auto moving = journey.view().observation;
        require(moving.owner && moving.state.velocity.length() > 0,
                "moving body before interruption");
        journey.pause();
        journey.frame(10);
        require(journey.view().observation.state == moving.state
                    && journey.view().observation.owner == moving.owner,
                "pause freezes test world, retains authority");
        journey.interrupt();
        require(journey.phase() == JourneyPhase::stopping
                    && journey.view().observation.owner == moving.owner,
                "requested stop is not a completed stop");
        finish(journey);
        const auto stopped = journey.view().observation;
        require(journey.phase() == JourneyPhase::stopped && !stopped.owner
                    && stopped.state.velocity.length() == 0 && stopped.time > moving.time
                    && (flight || stopped.state.support.has_value()),
                "real braking/landing completes before release");
        require(journey.report().proposal->revision == prepared.proposal->revision
                    && journey.report().smoothing->report.output
                           == prepared.smoothing->report.output,
                "planning snapshots independent of stop authority");
    }
}
void edits() {
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight, !flight));
        auto options = settings(flight, !flight);
        SceneJourney journey(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        require(journey.plan(), "edit baseline plan");
        ready(journey);
        const auto before = journey.view().observation;
        const auto old = journey.report();
        auto bad = options;
        bad.smoothing.models = {"unknown"};
        require(!journey.requestEdit(geometry.definition(), bad)
                    && journey.editReport().issue == EditIssue::settings
                    && journey.report().proposal->revision == old.proposal->revision
                    && journey.phase() == JourneyPhase::ready,
                "invalid draft preserves admitted profile and route");
        options.smoothing.settings.maximumAttempts = 0;
        require(journey.requestEdit(geometry.definition(), options), "quota edit queued");
        journey.frame(0);
        require(journey.editReport().phase == EditPhase::published
                    && journey.phase() == JourneyPhase::idle && !journey.report().proposal
                    && !journey.report().smoothing
                    && journey.view().observation.state == before.state
                    && journey.view().observation.time == before.time,
                "publication retires old snapshots without actuation/replan");
        require(journey.plan(), "explicit new-epoch plan");
        ready(journey);
        const auto updated = journey.report();
        require(updated.smoothing && updated.smoothing->accepted()
                    && updated.smoothing->report.statistics.attempts == 0
                    && !updated.smoothing->report.changed
                    && updated.smoothing->report.input != old.smoothing->report.input
                    && updated.smoothing->report.configuration
                           != old.smoothing->report.configuration,
                "new configuration and permissions bind only the new result");
        options.smoothing.enabled = false;
        require(journey.requestEdit(geometry.definition(), options), "disable edit queued");
        journey.frame(0);
        require(journey.plan(), "explicit disabled replan");
        ready(journey);
        require(!journey.report().smoothing && !journey.configuration().values().smoothing,
                "edited disable actually bypasses stage");
        finish(journey);
        require(journey.phase() == JourneyPhase::arrived, "edited path still physically executes");
    }
}
JourneySettings curveSelection(std::initializer_list<std::string_view> stages) {
    auto options = settings(true);
    auto& smoothing = options.smoothing;
    smoothing.allowReshape = true;
    require(smoothing.settings.gradient && smoothing.settings.maximumPasses >= stages.size(),
            "the generated profile owns the gradient parameters and pass cap");
    if (stages.size() == 1) {
        smoothing.settings.strategy = *stages.begin();
        smoothing.settings.chain.clear();
    } else {
        smoothing.settings.strategy.clear();
        smoothing.settings.chain.assign(stages.begin(), stages.end());
    }
    return options;
}
void curves() {
    const auto catmull = smoothingAlgorithms::catmullRom;
    const auto gradient = smoothingAlgorithms::gradientDescent;
    const auto run = [&](std::initializer_list<std::string_view> stages) {
        auto geometry = scene(definition(true));
        const auto options = curveSelection(stages);
        SceneJourney journey(
            geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
        const auto initial = journey.view().observation;
        require(journey.plan(), "selected smoothing plan");
        ready(journey);
        const auto report = journey.report();
        const auto& resolved = *journey.configuration().values().smoothing;
        const auto selected = resolved.strategies();
        require(std::equal(selected.begin(), selected.end(), stages.begin(), stages.end())
                    && report.smoothing && report.smoothing->accepted()
                    && report.smoothing->report.statistics.completedPasses == stages.size(),
                "the resolved strategy order reaches the native registry");
        const auto& stats = report.smoothing->report.statistics;
        std::printf("studio curves passes=%zu reshapes=%zu rejected=%zu phases=%zu\n",
                    stats.completedPasses,
                    stats.reshapes,
                    stats.rejectedReshapes,
                    report.proposal->phases);
        require(stats.reshapes > 0
                    && journey.view().prediction.size()
                           == report.proposal->phases * options.previewSamplesPerAction
                    && journey.view().observation.state == initial.state
                    && journey.view().observation.time == initial.time,
                "the displayed proposal samples a real reshape without actuation");
        finish(journey);
        const auto actual = journey.view().observation;
        require(journey.phase() == JourneyPhase::arrived && !actual.owner
                    && actual.time > initial.time
                    && (actual.state.position - geometry.definition().goal).length()
                           <= options.execution.positionTolerance
                    && journey.report().proposal->revision == report.proposal->revision,
                "observed movement settles on the same reshaped proposal");
    };
    run({catmull});
    run({gradient});
    run({gradient, catmull});
}
void curvePermissions() {
    auto geometry = scene(definition(true));
    auto options =
        curveSelection({smoothingAlgorithms::greedyShortcut, smoothingAlgorithms::catmullRom});
    options.smoothing.allowReshape = false;
    SceneJourney journey(
        geometry, {ground, volume}, options, {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "plan with independent reshape permission");
    settle(journey);
    const auto report = journey.report();
    require(journey.phase() == JourneyPhase::failed && report.smoothing
                && !report.smoothing->committed
                && report.smoothing->report.status == MovementStatus::unsupported
                && report.smoothing->report.statistics.completedPasses == 1
                && journey.view().observation.time == 0 && !journey.view().observation.owner
                && journey.view().prediction.empty(),
            "a late reshape permission refusal publishes no effects or fallback");
}
void curveEdits() {
    auto geometry = scene(definition(true));
    SceneJourney journey(
        geometry, {ground, volume}, settings(true), {1}, *std::pmr::new_delete_resource());
    require(journey.plan(), "baseline smoothing plan");
    ready(journey);
    const auto old = journey.report().proposal->revision;
    const auto initial = journey.view().observation;
    const auto ordered =
        curveSelection({smoothingAlgorithms::catmullRom, smoothingAlgorithms::gradientDescent});
    auto invalid = ordered;
    invalid.smoothing.settings.gradient->step = 1;
    require(!journey.requestEdit(geometry.definition(), invalid)
                && journey.editReport().issue == EditIssue::settings
                && journey.report().proposal->revision == old,
            "an invalid native parameter leaves the active scene and plan intact");
    require(journey.requestEdit(geometry.definition(), ordered), "ordered profile edit queued");
    journey.frame(0);
    require(journey.editReport().phase == EditPhase::published && !journey.report().proposal
                && journey.view().observation.state == initial.state
                && journey.view().observation.time == initial.time,
            "profile publication retires the old proposal without moving the body");
    require(journey.plan(), "new plan explicitly requested after edit");
    ready(journey);
    const auto report = journey.report();
    require(report.smoothing && report.proposal && report.smoothing->accepted()
                && report.smoothing->report.statistics.completedPasses == 2
                && report.proposal->revision != old
                && journey.configuration().values().smoothing->chain
                       == ordered.smoothing.settings.chain,
            "the edit publishes the new order and receives a new proposal");
    finish(journey);
    require(journey.phase() == JourneyPhase::arrived, "the edited chain reaches observed arrival");
}
void resources() {
    for (bool flight : {false, true}) {
        auto geometry = scene(definition(flight));
        auto options = settings(flight);
        Memory memory;
        for (bool output : {false, true}) {
            auto scarce = options;
            if (output)
                scarce.smoothing.settings.maximumOutputBytes = 0;
            else
                scarce.smoothing.settings.maximumScratchBytes = 0;
            {
                SceneJourney journey(geometry, {ground, volume}, scarce, {1}, memory);
                const auto profile = memory.live;
                require(journey.plan(), "zero smoothing quota search");
                settle(journey);
                require(
                    journey.phase() == JourneyPhase::failed
                        && journey.report().search.status == SearchStatus::found
                        && journey.report().smoothing && !journey.report().smoothing->accepted()
                        && journey.report().smoothing->report.status == MovementStatus::memoryLimit
                        && memory.live == profile && journey.view().observation.time == 0,
                    "smoothing cap refuses before effects, releases old proposal without fallback");
            }
            require(memory.live == 0, "failed quota attempt releases profile");
        }
        {
            SceneJourney journey(geometry, {ground, volume}, options, {1}, memory);
            const auto profile = memory.live;
            memory.refuse = [&] { return journey.searchReport().status == SearchStatus::found; };
            require(journey.plan(), "PMR refusal search");
            settle(journey);
            memory.refuse = {};
            require(journey.phase() == JourneyPhase::failed && journey.report().smoothing
                        && journey.report().smoothing->report.status
                               == MovementStatus::allocationFailure
                        && memory.live == profile && journey.view().observation.time == 0,
                    "upstream failure specifically at smoothing publishes no route or effects");
        }
        require(memory.live == 0, "PMR-failed owner releases profile");
        auto empty = options;
        empty.smoothing.models.clear();
        Memory one, two;
        {
            SceneJourney a(geometry, {ground, volume}, options, {1}, one),
                b(geometry, {ground, volume}, empty, {1}, two);
            require(a.plan() && b.plan(), "interleaved plans over shared topology");
            for (unsigned i = 0;
                 i < 10000
                 && (a.phase() == JourneyPhase::planning || b.phase() == JourneyPhase::planning);
                 ++i) {
                if (a.phase() == JourneyPhase::planning)
                    a.step();
                if (b.phase() == JourneyPhase::planning)
                    b.step();
            }
            ready(a);
            ready(b);
            require(b.report().smoothing->report.statistics.attempts == 0
                        && !b.report().smoothing->report.changed
                        && a.settings().smoothing.models != b.settings().smoothing.models
                        && a.report().smoothing->work <= a.navigationUsed(),
                    "independent profiles/grants, no registry history leakage");
        }
        require(one.live == 0 && two.live == 0, "isolated owners release their own payload");
    }
}
}
int main(int argc, char** argv) {
    try {
        require(argc == 2, "Studio smoothing category");
        const std::string_view category = argv[1];
        if (category == "journeys")
            journeys();
        else if (category == "permissions")
            permissions();
        else if (category == "authority")
            authority();
        else if (category == "edits")
            edits();
        else if (category == "resources")
            resources();
        else if (category == "curves")
            curves();
        else if (category == "curve-permissions")
            curvePermissions();
        else if (category == "curve-edits")
            curveEdits();
        else
            throw std::runtime_error("unknown Studio smoothing category");
        std::printf("studio smoothing %s: passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "studio smoothing: %s\n", error.what());
        return 1;
    }
}
