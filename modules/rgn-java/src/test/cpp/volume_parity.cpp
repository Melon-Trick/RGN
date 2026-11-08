// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "session_parity_support.h"
#include <rgn/navigation/navigation.h>
#include <rgn/world/volume.h>
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn_parity;
constexpr MovementBody body{42};
constexpr SourceRevision model{3, 1}, grant{5, 1};
constexpr MovementState start{{2, 4, 4}, {.25, 0, 0}, {}, 11};
constexpr MovementState goal{{14, 4, 4}, {.25, 0, 0}, {}, 11};
constexpr double step = .125, tolerance = 1e-6;
constexpr std::size_t samplingBytes = 1 << 16;

struct Scenario {
    std::string name, selection, expected;
    std::uint64_t revision{}, setupWork{}, work{};
    bool solid{};
    double control{};

    bool sharesProfile(const Scenario& other) const noexcept {
        return sessionStrategy(name) == sessionStrategy(other.name) && selection == other.selection
               && control == other.control && setupWork == other.setupWork;
    }
};

bool intersects(const Aabb& bounds, double margin) {
    const auto min = bounds.minimum(), max = bounds.maximum();
    return min.x <= 9 + margin && max.x >= 7 - margin && min.y <= 12 + margin && max.y >= -margin
           && min.z <= 12 + margin && max.z >= -margin;
}

struct Host final : MovementWorld, VolumeGeometry {
    explicit Host(const Scenario& scenario)
        : source_{1, scenario.revision}, solid_(scenario.solid) {}

    SourceRevision revision() const noexcept override {
        return source_;
    }
    void publish(SourceRevision source) noexcept {
        source_ = source;
    }
    Vec3 gravity() const noexcept override {
        return {0, -10, 0};
    }

    VolumeCheck classify(const Aabb& bounds, WorkContext& context) override {
        ++classifications;
        require(bounds.minimum().x >= 0 && bounds.maximum().x <= 16, "classify in the local frame");
        if (!context.work.consume(1))
            return {VolumeStatus::workLimit, VolumeRegion::unknown};
        if (!solid_ || !intersects(bounds, 0))
            return {VolumeStatus::ready, VolumeRegion::free};
        const auto min = bounds.minimum(), max = bounds.maximum();
        return {VolumeStatus::ready,
                min.x >= 7 && max.x <= 9 && max.y <= 12 && max.z <= 12 ? VolumeRegion::blocked
                                                                       : VolumeRegion::mixed};
    }

    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        const auto result = [&](MovementStatus status, MovementRefusal refusal = {}) {
            return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, source_};
        };
        if (!context.work.consume(1))
            return result(MovementStatus::workLimit);
        const auto sweep = trajectory.bounds(0, trajectory.duration());
        require(sweep.status == MovementStatus::ready && sweep.bounds, "whole-body sweep");
        const auto& request = candidate.request();
        require(request.body.value == body.value && candidate.modelRevision() == model
                    && !request.initial.support && !request.terminal.support,
                "physical callback receives the selected model and free-space body");
        ++validations;
        if (!context.work.consume(1))
            return result(MovementStatus::workLimit);
        return solid_ && intersects(*sweep.bounds, .1)
                   ? result(MovementStatus::refused, MovementRefusal::collision)
                   : result(MovementStatus::ready);
    }

    std::uint64_t classifications{}, validations{};

private:
    SourceRevision source_;
    bool solid_;
};

NavigationConfigurationResult resolve(const Scenario& scenario, std::pmr::memory_resource& memory) {
    WorkBudget work(scenario.setupWork);
    const MovementDescription movement{{100, 100, 100, 10},
                                       MovementMetric::spatial,
                                       {1, 0, 0},
                                       MovementContact::endpointSupport,
                                       EndpointSupport::forbidden,
                                       {},
                                       scenario.control};
    const double duration = 2;
    const std::array entries{
        MovementCatalogueInput{"volume", model, movement, {100, {&duration, 1}}}};
    const MovementCatalogueLimits limits{1, 32, 1, 4096};
    const auto catalogue =
        MovementCatalogueBuilder().entries(entries).build({11, 1}, limits, work, memory);
    require(bool(catalogue.catalogue), "catalogue setup");
    const std::array<std::string_view, 1> selected{scenario.selection};
    NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                {1024, 2048, 1 << 22},
                                {1 << 18, tolerance, tolerance},
                                {64, 1 << 18, 1 << 18},
                                {tolerance, tolerance, tolerance, step, samplingBytes},
                                1 << 20};
    if (const auto strategy = sessionStrategy(scenario.name); !strategy.empty()) {
        settings.strategy = strategy;
        settings.incremental = NavigationIncrementalResources{sessionScratch, 3};
    }
    auto resolved = NavigationConfigurationBuilder()
                        .common(settings, {12, 1})
                        .requestPolicy({})
                        .movements(*catalogue.catalogue, selected, {12, 1})
                        .movementRequestPolicy({})
                        .resolve({12, 1}, {settings.strategy.size(), limits}, work, memory);
    require(work.used() > 0 && work.used() <= scenario.setupWork, "profile grant");
    return resolved;
}

bool near(Vec3 actual, Vec3 expected) {
    return (actual - expected).length() < tolerance;
}

void observeArrival(NavigationPlan& plan,
                    Host& host,
                    std::ostream& out,
                    std::uint64_t phases,
                    double duration,
                    std::pmr::memory_resource& memory) {
    auto owner = plan.execution(grant);
    require(bool(owner), "admit Volume plan");
    MovementObservation observation{body, host.revision(), 1, 0, start, {}};
    std::uint64_t transitions{}, sequence{};
    bool deferred = false;
    const auto limit = static_cast<std::uint64_t>(duration / step) + phases + 1;
    for (std::uint64_t tick = 0; tick < limit && !owner->arrival(); ++tick) {
        const auto proposal = owner->propose(observation, step);
        require(proposal.command && proposal.update.report.authority == ExecutionAuthority::unknown,
                "propose without confirming arrival");
        const auto& command = *proposal.command;
        require(command.execution() == grant && command.sequence() == ++sequence
                    && command.before().version == observation.version,
                "receipt identity and order");
        switch (command.kind()) {
            case MovementCommandKind::begin:
                require(!observation.owner, "begin from free body");
                observation.owner = grant;
                break;
            case MovementCommandKind::transition:
                require(observation.owner == grant
                            && near(observation.state.position,
                                    command.candidate().request().initial.position),
                        "transition from the observed junction");
                ++transitions;
                break;
            case MovementCommandKind::advance:
                require(observation.owner == grant, "advance under the same grant");
                if (!deferred) {
                    const auto unknown = owner->acknowledge(
                        {grant, sequence, ExecutionReceiptStatus::unknown, {}, {}});
                    require(unknown.report.authority == ExecutionAuthority::unknown
                                && owner->pending() && owner->pending()->sequence() == sequence,
                            "unknown receipt preserves the pending effect");
                    out << " UNKNOWN " << sequence;
                    deferred = true;
                }
                advance(observation, command, host, samplingBytes, memory);
                if (command.final())
                    observation.owner.reset();
                break;
            default:
                require(false, "unexpected interruption");
        }
        ++observation.version;
        const auto received =
            owner->acknowledge({grant, sequence, ExecutionReceiptStatus::applied, {}, observation});
        require(received.report.phase == ExecutionPhase::active
                    || received.report.phase == ExecutionPhase::completed,
                "applied observation progresses");
    }
    const auto arrival = owner->arrival();
    require(arrival && owner->report().phase == ExecutionPhase::completed
                && owner->report().authority == ExecutionAuthority::notOwned && !arrival->owner
                && arrival->state == observation.state && arrival->version == observation.version
                && arrival->time == duration && near(arrival->state.position, goal.position)
                && near(arrival->state.velocity, goal.velocity) && transitions + 1 == phases,
            "final receipt publishes the observed arrival and releases authority");
    out << " ARRIVED " << transitions << ' ' << sequence << ' ' << arrival->version << ' '
        << units(arrival->time);
    traceVector(out, arrival->state.position);
    traceVector(out, arrival->state.velocity);
}

struct Attempt {
    const Scenario& scenario;
    Host host;
    WorkBudget work;
    std::unique_ptr<Volume> volume;
    std::unique_ptr<NavigationPlan> plan;

    Attempt(const Scenario& input,
            const NavigationConfiguration& configuration,
            std::pmr::memory_resource& memory)
        : scenario(input), host(input), work(input.work) {
        const auto bounds = Aabb::fromCorners({}, {16, 16, 16});
        require(bool(bounds), "volume bounds");
        auto geometry = SparseVolumeBuilder().build(host,
                                                    {*bounds, {1e6, -1e6, 2e6}, host.revision()},
                                                    VolumeSettings(3),
                                                    {1 << 20, 1 << 22, 1 << 20},
                                                    work,
                                                    memory);
        if (!geometry.volume) {
            require(geometry.status == VolumeStatus::workLimit && input.expected == "WORK_LIMIT"
                        && host.classifications == 0,
                    "attempt grant refuses before classification");
            return;
        }
        volume = std::move(geometry.volume);
        const std::array<VolumeMovementVariant, 1> variants{{{{}, 11}}};
        const SearchRegistry search;
        auto opened =
            NavigationBuilder()
                .body(body, host)
                .configuration(configuration)
                .search(search)
                .volume(*volume, variants, {1 << 20, 1 << 20, 1024})
                .open(agent(body).from(start).goal(goal), {2, input.revision}, work, memory);
        require(bool(opened.plan), "open Volume plan");
        plan = std::move(opened.plan);
    }

    void replay(std::pmr::memory_resource& memory) {
        std::ostringstream out;
        out << scenario.name << ' ' << scenario.expected;
        if (plan) {
            auto report = plan->report();
            for (int tick = 0; report.phase == NavigationPhase::planning && tick < 128; ++tick)
                report = plan->advance(32);
            const auto* sequence = plan->prepared();
            if (scenario.expected == "READY") {
                require(report.phase == NavigationPhase::ready && sequence
                            && (scenario.solid ? sequence->phases().size() > 1
                                               : sequence->phases().size() == 1),
                        "direct or multi-phase Volume route");
            } else {
                require(report.phase == NavigationPhase::failed
                            && report.search.status == SearchStatus::noPath && !sequence
                            && host.validations == 0 && scenario.expected == "NO_PATH",
                        "control bound refuses before host validation");
            }
            const auto classified = host.classifications;
            out << ' ' << classified << ' ' << host.validations;
            if (sequence) {
                const auto phases = sequence->phases().size();
                const auto duration = sequence->duration();
                out << ' ' << phases << ' ' << units(sequence->cost()) << ' ' << units(duration);
                auto previous = start;
                for (const auto& phase : sequence->phases()) {
                    const auto& request = phase.candidate.request();
                    require(request.initial == previous && phase.candidate.modelRevision() == model
                                && request.terminal.hostState == 11 && !request.terminal.support,
                            "exact phase continuity, model and host state");
                    traceVector(out, request.terminal.position);
                    traceVector(out, request.terminal.velocity);
                    out << ' ' << units(request.duration) << ' '
                        << units(phase.candidate.program().cost);
                    previous = request.terminal;
                }
                require(previous == goal, "exact planned goal");
                observeArrival(*plan, host, out, phases, duration, memory);
                require(classified > 0 && host.classifications == classified,
                        "execution retains the classified tree");
                out << ' ' << host.validations;
            }
        } else {
            out << " 0 0";
        }
        require(work.used() <= scenario.work, "attempt grant");
        std::cout << out.str() << '\n';
    }
};

void run(std::span<const Scenario> group, std::pmr::memory_resource& memory) {
    auto resolved = resolve(group.front(), memory);
    if (!resolved.configuration) {
        require(resolved.movementIssue == MovementCatalogueStatus::unknownKey, "unknown selection");
        for (const auto& scenario : group) {
            require(scenario.expected == "INVALID", "expected profile refusal");
            std::cout << scenario.name << " INVALID 0 0\n";
        }
        return;
    }
    if (!sessionStrategy(group.front().name).empty()) {
        require(group.size() == 1, "one scenario per session strategy");
        const auto& scenario = group.front();
        auto snapshot = std::make_shared<Host>(scenario);
        auto live = std::make_shared<Host>(scenario);
        WorkBudget work(scenario.work);
        auto geometry = SparseVolumeBuilder().build(
            *snapshot,
            {Aabb::fromCorners({}, {16, 16, 16}).value(), {1e6, -1e6, 2e6}, snapshot->revision()},
            VolumeSettings(3),
            {1 << 20, 1 << 22, 1 << 20},
            work,
            memory);
        require(bool(geometry.volume), "Volume session geometry");
        const std::array<VolumeMovementVariant, 1> variants{{{{}, 11}}};
        const IncrementalSearchRegistry registry;
        auto opened =
            NavigationBuilder()
                .body(body, live)
                .planning(snapshot)
                .configuration(*resolved.configuration)
                .search(registry)
                .volume(std::shared_ptr<Volume>(std::move(geometry.volume)),
                        variants,
                        {1 << 20, 1 << 20, 1024})
                .buildSession(
                    start, goal, {sessionSource, sessionGraph, sessionRequest}, work, memory);
        require(bool(opened.session), "open native Volume session");
        resolved.configuration.reset();
        auto changed = scenario;
        changed.revision = 2;
        changed.solid = true;
        auto blocked = std::make_shared<Host>(changed);
        changed.revision = 3;
        changed.solid = false;
        std::ostringstream out;
        out << scenario.name;
        replaySession(
            std::move(opened.session),
            *live,
            std::move(blocked),
            std::make_shared<Host>(changed),
            {body, live->revision(), 1, 0, start, {}},
            goal,
            3,
            samplingBytes,
            [&](SourceRevision source) { live->publish(source); },
            out,
            memory);
        require(snapshot->classifications == 1, "repair retains the classified root");
        std::cout << out.str() << '\n';
        return;
    }
    std::vector<std::unique_ptr<Attempt>> attempts;
    for (const auto& scenario : group)
        attempts.push_back(std::make_unique<Attempt>(scenario, *resolved.configuration, memory));
    resolved.configuration.reset();
    for (const auto& attempt : attempts)
        attempt->replay(memory);
}
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "expected fixture path");
        std::ifstream fixture(argv[1]);
        require(bool(fixture), "open Volume fixture");
        std::vector<Scenario> scenarios;
        std::string line;
        while (std::getline(fixture, line)) {
            if (line.empty() || line.front() == '#')
                continue;
            Scenario scenario;
            std::istringstream input(line);
            require(bool(input >> scenario.name >> scenario.revision >> scenario.solid
                         >> scenario.selection >> scenario.control >> scenario.setupWork
                         >> scenario.work >> scenario.expected),
                    "Volume scenario fields");
            scenarios.push_back(std::move(scenario));
        }
        require(fixture.eof() && !scenarios.empty(), "read Volume scenarios");
        auto remaining = std::span<const Scenario>(scenarios);
        while (!remaining.empty()) {
            std::size_t count = 1;
            while (count < remaining.size() && remaining.front().sharesProfile(remaining[count]))
                ++count;
            run(remaining.first(count), *std::pmr::new_delete_resource());
            remaining = remaining.subspan(count);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
