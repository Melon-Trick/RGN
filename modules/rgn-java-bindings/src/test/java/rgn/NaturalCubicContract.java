// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.dsl.VolumeNavigation;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

public final class NaturalCubicContract {
    private static final double ERROR = 1e-6;
    private static final long WORK = 1 << 22;
    private static final PlanSmoothing.Natural NATURAL = new PlanSmoothing.Natural(4, ERROR);
    private static final PlanSmoothing.Limits LIMITS =
        new PlanSmoothing.Limits(2, 4096, 64, 32, 1, 4, 1 << 20, 1 << 20);
    private NaturalCubicContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = VolumePlanner.load(Path.of(args[0]));
        mathematicsAndExecution(planner);
        refusals(planner);
        profiles();
        profileRealization();
        resources(planner);
        compositionAndBorrow(planner);
        invalidBorrow(planner);
        System.out.println(
            "PASS natural cubic: mathematics/execution, refusals, profiles, resources, composition/borrow");
    }

    private static PlanSmoothing.Settings settings(
        List<PlanSmoothing.Strategy> passes, PlanSmoothing.Limits limits) {
        return new PlanSmoothing.Settings(passes, limits, Optional.empty(), Optional.of(NATURAL));
    }
    private static PlanSmoothing.Settings natural() {
        return settings(List.of(PlanSmoothing.Strategy.NATURAL_CUBIC), LIMITS);
    }
    private static NavigationPlan open(VolumePlanner planner, Host host, PlanSmoothing.Settings settings) {
        var plan = planner.openWithSmoothing(
            VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL), host, settings);
        try {
            var report = plan.report();
            for (int i = 0; i < 256 && report.status() == Status.PLANNING; ++i)
                report = plan.advance(64);
            require(report.status() == Status.READY && report.phases() >= 3
                    && report.phases() <= LIMITS.maximumSpan(),
                "bounded multi-phase free-space route: " + report);
            return plan;
        } catch (Throwable error) {
            plan.close();
            throw error;
        }
    }
    private static PlanSmoothing.Input input(NavigationPlan plan, long work) {
        var version = plan.smoothingRevision().orElseThrow();
        return new PlanSmoothing.Input(version, new Revision(8, 1),
            new Revision(version.identity(), version.revision() + 1), List.of(0L), List.of(), true,
            work, 4096);
    }
    private static List<MovementPhase> phases(NavigationPlan plan) {
        var result = new ArrayList<MovementPhase>();
        for (long i = 0; i < plan.report().phases(); ++i) result.add(plan.phase(i).orElseThrow());
        return List.copyOf(result);
    }
    private static Vec3 add(Vec3 a, Vec3 b) {
        return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
    }
    private static Vec3 scale(Vec3 a, double s) {
        return new Vec3(a.x() * s, a.y() * s, a.z() * s);
    }
    private static double norm(Vec3 a) {
        return Math.hypot(Math.hypot(a.x(), a.y()), a.z());
    }
    // Independent Hermite endpoint formulas, evaluated from the published phases.
    private static Vec3 acceleration(MovementPhase p, boolean end) {
        var delta = add(p.terminal().position(), scale(p.initial().position(), -1));
        var first = p.initial().velocity();
        var last = p.terminal().velocity();
        double t = p.duration();
        return end ? add(scale(delta, -6 / (t * t)), scale(add(first, scale(last, 2)), 2 / t))
                   : add(scale(delta, 6 / (t * t)), scale(add(scale(first, 2), last), -2 / t));
    }
    private static void checkNatural(List<MovementPhase> curve) {
        require(
            norm(acceleration(curve.getFirst(), false)) <= ERROR, "natural initial acceleration");
        require(
            norm(acceleration(curve.getLast(), true)) <= ERROR, "natural terminal acceleration");
        for (int i = 1; i < curve.size(); ++i) {
            var previous = curve.get(i - 1);
            var next = curve.get(i);
            require(previous.terminal().equals(next.initial()), "full C0/C1 state join");
            require(norm(add(acceleration(previous, true), scale(acceleration(next, false), -1)))
                    <= ERROR,
                "C2 physical-time join");
        }
    }
    private static void mathematicsAndExecution(VolumePlanner planner) {
        var request = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        try (var plan = open(planner, new Host(), natural())) {
            var before = phases(plan);
            var result = plan.smooth(input(plan, WORK));
            require(result.status() == Status.READY && result.committed() && result.changed(),
                "natural curve is actually published: " + result);
            var after = phases(plan);
            require(before.size() == after.size()
                    && before.getFirst().initial().equals(after.getFirst().initial())
                    && before.getLast().terminal().equals(after.getLast().terminal()),
                "outer physical states preserved");
            checkNatural(after);
            var host = new ExecutionDriver(request.body(), request.world(), request.start());
            var execution = plan.admit(new Revision(9, 1));
            int advances = 0;
            for (int i = 0;
                i < 4096 && execution.report().phase() != MovementExecution.Phase.COMPLETED; ++i) {
                var proposal = execution.propose(host.current, .125);
                var command = proposal.command().orElseThrow();
                var references = ExecutionDriver.references(execution, command);
                if (references != null) {
                    var phase = command.phase();
                    double fraction = command.begin() / phase.duration();
                    var expected = add(scale(acceleration(phase, false), 1 - fraction),
                        scale(acceleration(phase, true), fraction));
                    require(
                        norm(add(references.begin().acceleration(), scale(expected, -1))) <= ERROR,
                        "native reference follows the independently derived acceleration");
                    ++advances;
                }
                execution.acknowledge(host.apply(command, references));
            }
            require(advances > 0 && execution.report().authority() == Authority.FREE
                    && execution.report().arrival().isPresent()
                    && norm(add(
                           host.current.state().position(), scale(request.goal().position(), -1)))
                        <= ERROR,
                "force-integrated arrival, no endpoint assignment");
        }
    }
    private static void refused(Runnable action, Status expected) {
        try {
            action.run();
            throw new AssertionError("Expected refusal " + expected);
        } catch (PlanningException error) {
            require(error.report().status() == expected, "explicit status " + error.report());
        }
    }
    private static void refusals(VolumePlanner planner) {
        var host = new Host();
        var request = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        for (var option : List.of(Optional.<PlanSmoothing.Natural>empty(),
                 Optional.of(new PlanSmoothing.Natural(Double.NaN, ERROR)),
                 Optional.of(new PlanSmoothing.Natural(1, -1)))) {
            refused(
                ()
                    -> planner.openWithSmoothing(request, host,
                        new PlanSmoothing.Settings(List.of(PlanSmoothing.Strategy.NATURAL_CUBIC),
                            LIMITS, Optional.empty(), option)),
                Status.INVALID);
        }
        require(host.classifications == 0, "invalid configuration before host queries");
        try (var plan = open(planner, host, natural())) {
            var before = phases(plan);
            host.reject = true;
            var report = plan.smooth(input(plan, WORK));
            require(report.status() == Status.REFUSED && !report.committed()
                    && phases(plan).equals(before),
                "physical refusal is atomic: " + report);
        }
    }
    private static void profiles() {
        NavigationSections.Report saved;
        var override = new PlanSmoothing.Settings(List.of(PlanSmoothing.Strategy.NATURAL_CUBIC),
            LIMITS, Optional.empty(), Optional.of(new PlanSmoothing.Natural(.75, .00001)));
        var section = NavigationSections.builder().smoothing(override).build();
        var builder = ProfileRequestContract.builder()
                          .smoothing(natural())
                          .requestPolicy(NavigationSections.Policy.allow(Section.SMOOTHING))
                          .repair(new NavigationProfile.RepairSettings(new Revision(202, 1),
                              IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024));
        try (var parent = ProfileRequestContract.root(builder);
            var inherited = parent.forRequest(MovementRequestContract.navigation(true),
                NavigationSections.builder().build(), SectionRequestContract.LIMITS);
            var child = parent.forRequest(
                MovementRequestContract.navigation(true), section, SectionRequestContract.LIMITS)) {
            require(inherited.sectionRequestReport()
                        .orElseThrow()
                        .configuration()
                        .orElseThrow()
                        .smoothing()
                        .orElseThrow()
                        .natural()
                        .orElseThrow()
                        .equals(NATURAL),
                "profile creation and inherited typed settings");
            saved = child.sectionRequestReport().orElseThrow();
            for (var configuration :
                List.of(saved.configuration().orElseThrow(), saved.repair().orElseThrow())) {
                var value = configuration.smoothing().orElseThrow();
                require(value.natural().orElseThrow().equals(override.natural().orElseThrow())
                        && value.strategies().equals(List.of("rgn.natural-cubic"))
                        && configuration.origins().request().contains(Section.SMOOTHING),
                    "static and repair use the same typed snapshot");
            }
        }
        require(saved.configuration()
                    .orElseThrow()
                    .smoothing()
                    .orElseThrow()
                    .natural()
                    .orElseThrow()
                    .maximumDisplacement()
                == .75,
            "inspection survives native owners");
        try (var parent = ProfileRequestContract.root(ProfileRequestContract.builder())) {
            refused(()
                        -> parent.forRequest(MovementRequestContract.navigation(false), section,
                            SectionRequestContract.LIMITS),
                Status.REFUSED);
        }
    }
    private static void profileRealization() {
        var request = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        var caps = request.limits();
        var execution = caps.preparation();
        var move = request.moves().getFirst();
        var builder =
            NavigationProfile.profile()
                .routing(request.settings().strategy())
                .execution(request.settings().execution())
                .limits(new NavigationProfile.Limits(caps.searchStates(), caps.queueEntries(),
                    caps.searchBytes(), caps.pathBytes(), execution.checkBytes(),
                    execution.sequencePhases(), execution.sequenceScratchBytes(),
                    execution.sequenceBytes(), execution.samplingBytes()))
                .movements(List.of(new NavigationProfile.NamedMove("volume", move.movement(),
                               OptionalDouble.of(move.maximumControlAcceleration()))),
                    List.of("volume"))
                .smoothing(natural())
                .requestPolicy(NavigationSections.Policy.allow(Section.SMOOTHING));
        try (var parent = ProfileRequestContract.root(builder);
            var child = parent.forRequest(MovementRequestContract.navigation(false),
                NavigationSections.builder().smoothing(natural()).build(),
                SectionRequestContract.LIMITS)) {
            parent.close();
            try (var plan = new VolumeNavigation()
                     .agent(request.body())
                     .usingProfile(child)
                     .in(new VolumeNavigation.World(
                         request.world(), request.domain(), request.gravity()))
                     .variants(request.variants())
                     .from(request.start())
                     .goal(request.goal())
                     .open(request.request(), new Host(),
                         new VolumeRequest.AttemptLimits(execution.work(), execution.inputBytes(),
                             caps.volumeTemporaryBytes(), caps.volumeRetainedBytes(),
                             caps.volumeCells(), caps.sourceBytes(), caps.sourceScratchBytes(),
                             caps.proposalsPerState()))) {
                child.close();
                var ready = plan.report();
                for (int i = 0; i < 256 && ready.status() == Status.PLANNING; ++i)
                    ready = plan.advance(64);
                require(ready.status() == Status.READY && ready.phases() >= 3,
                    "fluent profile route after both profile owners close");
                var report = plan.smooth(input(plan, WORK));
                require(report.status() == Status.READY && report.committed() && report.changed(),
                    "profile selection reaches the native natural algorithm: " + report);
                checkNatural(phases(plan));
            }
        }
    }
    private static void resources(VolumePlanner planner) {
        long work;
        try (var plan = open(planner, new Host(), natural())) {
            var before = phases(plan);
            var zero = plan.smooth(input(plan, 0));
            require(zero.status() == Status.WORK_LIMIT && !zero.committed()
                    && phases(plan).equals(before),
                "no implicit budget growth");
            var input = input(plan, WORK);
            var completed = plan.smooth(input);
            require(completed.status() == Status.READY && completed.changed(), "resource witness");
            work = completed.work();
            require(plan.smooth(input).status() == Status.STALE, "old version is not reusable");
        }
        for (int shortage = 0; shortage <= 1; ++shortage) {
            try (var plan = open(planner, new Host(), natural())) {
                var before = phases(plan);
                var result = plan.smooth(input(plan, work - shortage));
                require(shortage == 0 ? result.status() == Status.READY && result.committed()
                                      : result.status() == Status.WORK_LIMIT && !result.committed()
                            && phases(plan).equals(before),
                    "exact native work boundary: " + result);
            }
        }
        var tiny = new PlanSmoothing.Limits(2, 4096, 64, 32, 1, 4, 0, 1 << 20);
        try (var plan = open(planner, new Host(),
                 settings(List.of(PlanSmoothing.Strategy.NATURAL_CUBIC), tiny))) {
            var before = phases(plan);
            var result = plan.smooth(input(plan, WORK));
            require(result.status() == Status.MEMORY_LIMIT && !result.committed()
                    && phases(plan).equals(before),
                "scratch failure preserves the plan");
        }
    }
    private static void compositionAndBorrow(VolumePlanner planner) {
        var chain = new PlanSmoothing.Settings(
            List.of(PlanSmoothing.Strategy.GRADIENT_DESCENT, PlanSmoothing.Strategy.NATURAL_CUBIC),
            LIMITS, Optional.of(new PlanSmoothing.Gradient(1, .125, .2, .001, 2)),
            Optional.of(NATURAL));
        try (var plan = open(planner, new Host(), chain)) {
            var result = plan.smooth(input(plan, WORK));
            require(result.status() == Status.READY && result.committed() && result.changed()
                    && result.completedPasses() == 2,
                "ordered native composition");
            checkNatural(phases(plan));
        }
        SmoothingPass[] expired = {null};
        try (var plan = open(
                 planner, new Host(), settings(List.of(PlanSmoothing.Strategy.HOST), LIMITS))) {
            var original = phases(plan);
            var result = plan.smooth(input(plan, WORK), (pass, available) -> {
                expired[0] = pass;
                var crossThread = new AtomicReference<Status>();
                var thread = new Thread(() -> crossThread.set(pass.inspect().status()));
                thread.start();
                try {
                    thread.join();
                } catch (InterruptedException error) {
                    Thread.currentThread().interrupt();
                    throw new AssertionError(error);
                }
                require(crossThread.get() == Status.STALE,
                    "borrow cannot invoke the native pass from another thread");
                var first = pass.phase(0).value().orElseThrow();
                var state = first.phase().terminal();
                var trial = pass.reshape(List.of(new SmoothingPass.Knot(
                                             state.position(), state.velocity(), first.end())),
                    new SmoothingPass.CurveConstraints(ERROR, true));
                require(trial.status() == Status.READY && !trial.accepted(),
                    "constrained trial keeps original knots");
                var altered =
                    pass.reshape(List.of(new SmoothingPass.Knot(state.position(),
                                     add(state.velocity(), new Vec3(.125, 0, 0)), first.end())),
                        new SmoothingPass.CurveConstraints(ERROR, true));
                require(altered.status() == Status.READY && !altered.accepted(),
                    "realized non-natural reference is rejected before publication");
                while (pass.inspect().position() < pass.inspect().phases())
                    require(pass.keep() == Status.READY, "cover borrowed input");
                return new SmoothingPass.Result(Status.READY, 1);
            });
            require(result.status() == Status.READY && result.committed()
                    && phases(plan).equals(original)
                    && expired[0].inspect().status() == Status.STALE,
                "callback delegates native checks and expires");
            require(expired[0]
                        .reshape(List.of(), new SmoothingPass.CurveConstraints(ERROR, true))
                        .status()
                    == Status.STALE,
                "constrained overload respects lifetime");
        }
    }
    private static void invalidBorrow(VolumePlanner planner) {
        try (var plan = open(
                 planner, new Host(), settings(List.of(PlanSmoothing.Strategy.HOST), LIMITS))) {
            var original = phases(plan);
            var result = plan.smooth(input(plan, WORK), (pass, available) -> {
                var first = pass.phase(0).value().orElseThrow();
                var state = first.phase().terminal();
                var trial = pass.reshape(List.of(new SmoothingPass.Knot(
                                             state.position(), state.velocity(), first.end())),
                    new SmoothingPass.CurveConstraints(-1, true));
                require(trial.status() == Status.INVALID && !trial.accepted(),
                    "invalid curve allowance is explicit");
                // Returning success cannot clear the shared owner's fault.
                return new SmoothingPass.Result(Status.READY, 1);
            });
            require(result.status() == Status.INVALID && !result.committed()
                    && phases(plan).equals(original),
                "ignored curve failure remains atomic");
        }
    }
    private static void require(boolean condition, String description) {
        if (!condition)
            throw new AssertionError(description);
    }
    /** Deliberately refined, obstacle-free test domain; certification remains host-owned. */
    private static final class Host implements VolumeHost {
        long classifications;
        boolean reject;
        public Classification classify(Bounds bounds, long available) {
            if (available == 0)
                return new Classification(Status.WORK_LIMIT, null, 0);
            ++classifications;
            return new Classification(Status.READY,
                bounds.maximum().x() - bounds.minimum().x() > 2 ? Region.MIXED : Region.FREE, 1);
        }
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long available) {
            if (available == 0)
                return new Validation(Status.WORK_LIMIT, 0);
            require(
                body == 42 && phase.model().equals(new Revision(3, 1)), "actual host body/model");
            return new Validation(reject ? Status.COLLISION : Status.READY, 1);
        }
    }
}
