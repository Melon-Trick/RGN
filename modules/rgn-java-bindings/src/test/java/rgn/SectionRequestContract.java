// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.EnumSet;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.steering.Steering;
import rgn.movement.MovementPhase;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.Incremental;
import rgn.navigation.configuration.NavigationSections.Limits;
import rgn.navigation.configuration.NavigationSections.Policy;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumePlanner;
import rgn.support.Revision;
import rgn.support.Status;

public final class SectionRequestContract {
    static final Policy ALL = new Policy(EnumSet.allOf(Section.class));
    static final Limits LIMITS = new Limits(
        new MovementRequest.Limits(ProfileRequestContract.RESOLUTION, 16384, 4096, 32768), 16384,
        16, 16384, 16384);
    private static final GroundRequest FIXTURE = ProfileRequestContract.FIXTURE;
    private SectionRequestContract() {}
    public static void main(String[] args) throws Exception {
        if (args.length == 3) {
            if (!"integrated-smoothing".equals(args[2]))
                throw new IllegalArgumentException(args[2]);
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
            integratedSmoothing(GroundPlanner.load(Path.of(args[0])));
            return;
        }
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = GroundPlanner.load(Path.of(args[0]));
        permissions();
        valuesAndOwnership();
        resources();
        physicalEffects(planner);
        compositions(planner, Path.of(args[0]));
        System.out.println(
            "PASS Java request sections: permissions, values/ownership, resources, physics, compositions/repair");
    }
    static NavigationRequest navigation(boolean repair) {
        return MovementRequestContract.navigation(repair);
    }
    static NavigationSections.Builder controls() {
        return NavigationSections.builder()
            .strategy(SearchStrategy.DIJKSTRA)
            .checks(new Checks(16384, .001, .002))
            .sequence(new Sequence(32, 32768, 65536))
            .execution(new Execution(.01, .02, .003, .0625, 32768));
    }
    static NavigationSections basic() {
        return controls().build();
    }
    private static NavigationSections full() {
        var settings =
            new Steering.Settings(3, 8, .1, 1, OptionalDouble.of(2),
                                  new Steering.PredictionSettings(1, OptionalDouble.of(4)),
                                  new Steering.RangeSettings(0, 2, 4, 2), OptionalDouble.of(-2),
                                  new Steering.FacingSettings(1, 2, 4));
        var steering = new SteeringSettings(
            settings, 2, 4096,
            new Steering.CompositionSettings(OptionalDouble.of(1), OptionalDouble.of(2)),
            Optional.of(new Steering.SpringSettings(2, 1, .125, OptionalDouble.of(2))));
        return controls()
            .steering(steering)
            .smoothing(builtinSmoothing())
            .following(following(List.of(1., .5, 0.)))
            .steeringAvoidance(
                new Avoidance(new Revision(191, 1), new OrientedFollowing.Avoidance(.01, 16, 4)))
            .build();
    }
    private static PlanSmoothing.Settings builtinSmoothing() {
        return new PlanSmoothing.Settings(
            List.of(PlanSmoothing.Strategy.GREEDY_SHORTCUT, PlanSmoothing.Strategy.CATMULL_ROM),
            new PlanSmoothing.Limits(2, 4096, 16, 8, 4, 8, 65536, 65536),
            Optional.of(new PlanSmoothing.Gradient(1, .125, 1, .01, 4)));
    }
    static Following following(List<Double> weights) {
        return new Following(Optional.of("rgn.seek"), weights, 1, 64, 2, 4, 8, 3, 32, 65536, 65536,
                             2, Optional.empty(), Optional.empty());
    }
    private static NavigationProfile root(boolean repair) {
        var builder = ProfileRequestContract.builder().requestPolicy(ALL).movementRequestPolicy(
            new MovementRequest.Policy(true, true, true));
        if (repair)
            builder.repair(new NavigationProfile.RepairSettings(
                new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024));
        return ProfileRequestContract.root(builder);
    }
    private static void permissions() throws InterruptedException {
        var mutable = EnumSet.of(Section.CHECKS);
        var policy = new Policy(mutable);
        mutable.clear();
        require(policy.allowed().contains(Section.CHECKS), "policy owns its set");
        try (var parent = ProfileRequestContract.root(
                 ProfileRequestContract.builder().repair(new NavigationProfile.RepairSettings(
                     new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024)))) {
            failed(()
                       -> parent.forRequest(
                           navigation(true),
                           NavigationSections.builder().strategy(SearchStrategy.DIJKSTRA).build(),
                           LIMITS),
                   Status.REFUSED);
            failed(()
                       -> parent.forRequest(navigation(true),
                                            NavigationSections.builder()
                                                .incremental(new Incremental(
                                                    IncrementalStrategy.LPA_STAR, 65536, 127))
                                                .build(),
                                            LIMITS),
                   Status.REFUSED);
        }
        try (var parent = ProfileRequestContract.root(
                 ProfileRequestContract.builder().requestPolicy(ALL).requestPolicy(
                     new NavigationRequest.Policy(false, false)))) {
            failed(() -> parent.forRequest(navigation(false), basic(), LIMITS), Status.REFUSED);
        }
        try (var parent = ProfileRequestContract.root(
                 ProfileRequestContract.builder()
                     .requestPolicy(Policy.allow(Section.INCREMENTAL))
                     .repair(new NavigationProfile.RepairSettings(
                         new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024)))) {
            var override =
                NavigationSections.builder()
                    .incremental(new Incremental(IncrementalStrategy.LPA_STAR, 65536, 127))
                    .build();
            try (var child = parent.forRequest(navigation(true), override, LIMITS)) {
                var report = child.sectionRequestReport().orElseThrow();
                var repair = report.repair().orElseThrow();
                require(repair.strategy().equals("rgn.lpastar") &&
                            repair.origins().request().contains(Section.INCREMENTAL) &&
                            !report.configuration().orElseThrow().origins().request().contains(
                                Section.INCREMENTAL),
                        "the incremental grant changes only repair");
            }
            failed(() -> parent.forRequest(navigation(true), basic(), LIMITS), Status.REFUSED);
        }
        try (var parent = root(false)) {
            failed(()
                       -> parent.forRequest(navigation(false),
                                            NavigationSections.builder()
                                                .incremental(new Incremental(
                                                    IncrementalStrategy.LPA_STAR, 65536, 127))
                                                .build(),
                                            LIMITS),
                   Status.UNSUPPORTED);
            failed(()
                       -> parent.forRequest(
                           navigation(false),
                           NavigationSections.builder()
                               .execution(new Execution(.01, .02, .003, Double.NaN, 32768))
                               .build(),
                           LIMITS),
                   Status.INVALID);
            var error = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    parent.forRequest(navigation(false), basic(), LIMITS);
                } catch (Throwable failure) {
                    error.set(failure);
                }
            });
            thread.start();
            thread.join();
            require(error.get() instanceof PlanningException &&
                        ((PlanningException)error.get()).report().status() == Status.WRONG_THREAD,
                    "owner thread");
        }
    }
    private static void valuesAndOwnership() {
        var weights = new ArrayList<>(List.of(1., .5, 0.));
        var immutable = following(weights);
        weights.set(1, .25);
        require(immutable.weights().get(1) == .5, "following owns weights");
        NavigationSections.Report saved;
        var original = full();
        try (var parent = root(true);
             var child = parent.forRequest(
                 navigation(true),
                 new NavigationSections(
                     original.strategy(), original.checks(), original.sequence(),
                     original.execution(),
                     Optional.of(new Incremental(IncrementalStrategy.LPA_STAR, 65536, 127)),
                     original.steering(), original.smoothing(), Optional.of(immutable),
                     original.steeringAvoidance(), original.steeringChoice()),
                 MovementRequestContract.costOverride("surface", new Revision(3, 2)), LIMITS)) {
            saved = child.sectionRequestReport().orElseThrow();
            var first = saved.configuration().orElseThrow();
            var second = saved.repair().orElseThrow();
            require(first.strategy().equals("rgn.dijkstra") &&
                        second.strategy().equals("rgn.lpastar"),
                    "static/repair families");
            require(first.checks().positionError() == .001 &&
                        first.execution().positionError() == .01 &&
                        first.sequence().phases() == 32 &&
                        second.incremental().orElseThrow().changedStates() == 127,
                    "independent native sections");
            var steering = first.steering().orElseThrow();
            require(steering.settings().prediction().maximumAcceleration().orElseThrow() == 4 &&
                        steering.settings().range().preferredDistance() == 2 &&
                        steering.settings().facing().maximumSpeed() == 2 &&
                        steering.settings().tangentialSpeed().orElseThrow() == -2 &&
                        steering.composition().planeResponseTime().orElseThrow() == 1 &&
                        steering.composition().rendezvousResponseTime().orElseThrow() == 2 &&
                        steering.spring().orElseThrow().preferredDistance().orElseThrow() == 2,
                    "all steering options");
            require(
                first.smoothing().orElseThrow().strategies().equals(
                    List.of("rgn.greedy-shortcut", "rgn.catmull-rom")) &&
                    first.smoothing().orElseThrow().gradient().orElseThrow().maximumIterations() ==
                        4,
                "native smoothing chain and gradient");
            require(first.origins().request().contains(Section.FOLLOWING) &&
                        first.origins().request().containsAll(EnumSet.of(
                            Section.STRATEGY, Section.CHECKS, Section.SEQUENCE, Section.EXECUTION,
                            Section.STEERING, Section.SMOOTHING, Section.STEERING_AVOIDANCE)) &&
                        !first.origins().present().contains(Section.STEERING_CHOICE) &&
                        saved.following().candidates() == 3 && !saved.following().sharedTable() &&
                        !saved.repairFollowing().sharedTable() &&
                        saved.movement().configuration().orElseThrow().changedEntries() == 1,
                    "one atomic section/movement resolution");
            parent.close();
            child.close();
            require(child.sectionRequestReport().orElseThrow().equals(saved),
                    "report independent of handles");
        }
        require(saved.configuration().orElseThrow().following().orElseThrow().weights().equals(
                    List.of(1., .5, 0.)) &&
                    saved.configuration()
                            .orElseThrow()
                            .steeringAvoidance()
                            .orElseThrow()
                            .frame()
                            .identity() == 191,
                "owned copied report");
    }

    private static Limits limits(long work, long wire, long following, long passes, long report) {
        var old = LIMITS.movement().navigation();
        var navigation = new NavigationRequest.Limits(work, old.strategyKeyBytes(), old.movements(),
                                                      old.movementKeyBytes(), old.durations(),
                                                      old.followingCandidates());
        return new Limits(new MovementRequest.Limits(navigation, wire, 4096, 32768), following,
                          passes, report, 16384);
    }
    private static void resources() {
        try (var parent = root(true)) {
            long peak, work;
            try (var child = parent.forRequest(navigation(true), full(), LIMITS)) {
                var result = child.sectionRequestReport().orElseThrow();
                peak = result.followingPeakBytes();
                work = result.movement().work();
            }
            try (var exact = parent.forRequest(navigation(true), full(),
                                               limits(8192, 16384, peak, 16, 16384))) {
                require(exact.sectionRequestReport().orElseThrow().followingPeakBytes() == peak,
                        "combined exact quota");
            }
            failed(()
                       -> parent.forRequest(navigation(true), full(),
                                            limits(8192, 16384, peak - 1, 16, 16384)),
                   Status.MEMORY_LIMIT);
            failed(()
                       -> parent.forRequest(navigation(true), full(),
                                            limits(work - 1, 16384, 16384, 16, 16384)),
                   Status.WORK_LIMIT);
            var before = failed(()
                                    -> parent.forRequest(navigation(true), full(),
                                                         limits(8192, 0, 16384, 16, 16384)),
                                Status.MEMORY_LIMIT);
            var conversion = before.movementRequestReport().orElseThrow();
            require(conversion.status() == Status.MEMORY_LIMIT && conversion.navigation().isEmpty() &&
                        conversion.configuration().isEmpty() && conversion.repair().isEmpty() &&
                        before.sectionRequestReport().isEmpty(),
                    "wire refusal exposes only the failed native conversion");
            var after = failed(() -> parent.forRequest(navigation(true), full(),
                                       limits(8192, 16384, 16384, 16, 0)), Status.MEMORY_LIMIT);
            require(after.report().work() == work &&
                        after.movementRequestReport().orElseThrow().status() == Status.READY &&
                        after.sectionRequestReport().isEmpty() && after.getCause() == null,
                    "native debit retained when the report quota refuses publication");
            var shortPasses = failed(() -> parent.forRequest(navigation(true), full(),
                                             limits(8192, 16384, 16384, 1, 16384)), Status.MEMORY_LIMIT);
            require(shortPasses.movementRequestReport().orElseThrow().configuration().isEmpty() &&
                        shortPasses.sectionRequestReport().isEmpty(),
                    "smoothing limit refuses during native input conversion");
            try (var child = parent.forRequest(navigation(true), basic(), LIMITS)) {
                failed(()
                           -> child.forRequest(
                               new NavigationRequest(new Revision(205, 1),
                                                     Optional.of(new Revision(206, 1)),
                                                     Optional.empty(), OptionalLong.empty()),
                               basic(), LIMITS),
                       Status.INVALID);
            }
        }
        independentKeyLimits();
    }
    private static void independentKeyLimits() {
        String key = "host.surface.with.a.long.declared.key";
        var builder = ProfileRequestContract.builder()
                          .requestPolicy(ALL)
                          .movementRequestPolicy(new MovementRequest.Policy(false, true, false))
                          .movements(List.of(new NavigationProfile.NamedMove(
                                         key, FIXTURE.moves().getFirst(), OptionalDouble.empty())),
                                     List.of(key));
        var navigationLimits = new NavigationRequest.Limits(8192, 16, 4, 64, 4, 128);
        var limits = new Limits(new MovementRequest.Limits(navigationLimits, 16384, 4096, 32768),
                                16384, 16, 16384, 16384);
        try (var parent = ProfileRequestContract.root(builder);
             var child = parent.forRequest(
                 navigation(false), basic(),
                 MovementRequestContract.costOverride(key, new Revision(3, 2)), limits)) {
            require(key.length() > navigationLimits.strategyKeyBytes() &&
                        child.movementRequestReport()
                                .orElseThrow()
                                .configuration()
                                .orElseThrow()
                                .changedEntries() == 1,
                    "movement keys retain their independent cap within the shared wire quota");
        }
    }
    private static NavigationPlan.Report finish(NavigationPlan plan, Status expected) {
        var report = plan.report();
        for (int i = 0; i < 128 && report.status() == Status.PLANNING; ++i)
            report = plan.advance(64);
        require(report.status() == expected, "expected " + expected + ": " + report);
        return report;
    }
    private static NavigationPlan open(GroundPlanner planner, NavigationProfile profile,
                                       GroundHost host) {
        return ProfileRequestContract.chain(planner, profile)
            .open(FIXTURE.request(), host, AttemptLimits.from(FIXTURE.limits()));
    }
    private static void physicalEffects(GroundPlanner planner) {
        try (var parent = root(false);
             var child = parent.forRequest(
                 navigation(false), basic(),
                 MovementRequestContract.costOverride("surface", new Revision(3, 2)), LIMITS);
             var plan = open(planner, child, new GroundContract.Host(.5));
             var tall = open(planner, child, new GroundContract.Host(1))) {
            child.close();
            parent.close();
            require(finish(plan, Status.READY).cost() == 0 &&
                        plan.phase(0).orElseThrow().model().equals(new Revision(3, 2)),
                    "real mixed section/movement plan");
            finish(tall, Status.NO_PATH);
            driveToObservedArrival(plan);
        }
        try (var parent = root(false);
             var child = parent.forRequest(
                 navigation(false), controls().sequence(new Sequence(0, 32768, 65536)).build(),
                 LIMITS);
             var plan = open(planner, child, new GroundContract.Host(.5))) {
            finish(plan, Status.MEMORY_LIMIT);
        }
        try (var parent = root(false)) {
            var host = new GroundContract.Host(.5);
            GroundHost reentrant = new GroundHost() {
                @Override
                public Sample sample(int polygon, Vec3 point, long work) {
                    return host.sample(polygon, point, work);
                }
                @Override
                public Validation validate(long body, MovementPhase phase, Bounds bounds,
                                           long work) {
                    var error = failed(()
                                           -> parent.forRequest(navigation(false), basic(), LIMITS),
                                       Status.REENTRANT);
                    require(error.sectionRequestReport().isEmpty() &&
                                error.movementRequestReport().isEmpty(),
                            "untouched reentry output");
                    return host.validate(body, phase, bounds, work);
                }
            };
            try (var plan = open(planner, parent, reentrant)) {
                finish(plan, Status.READY);
            }
        }
        smoothing(planner);
        integratedSmoothing(planner);
    }
    static void driveToObservedArrival(NavigationPlan plan) {
        var execution = plan.admit(new Revision(50, 1));
        var driver = new ExecutionDriver(FIXTURE.body(), FIXTURE.world(), FIXTURE.start());
        int advances = 0;
        MovementExecution.Report report = null;
        for (int i = 0; i < 80; ++i) {
            var proposal = execution.propose(driver.current, .125);
            var command = proposal.command().orElseThrow(() -> new AssertionError(proposal));
            if (command.kind() == CommandKind.ADVANCE) {
                advances++;
                require(command.end() - command.begin() <= .0625, "changed maximum execution step");
            }
            var receipt =
                driver.apply(command, ExecutionDriver.references(execution, command), state -> {
                    if (!command.finalAdvance())
                        return state;
                    var p = state.position();
                    return new State(new Vec3(p.x() + .005, p.y(), p.z()), state.velocity(),
                                     state.support(), state.hostState());
                });
            report = execution.acknowledge(receipt);
            if (report.phase() == MovementExecution.Phase.COMPLETED)
                break;
        }
        require(advances == 32 && report != null &&
                    report.phase() == MovementExecution.Phase.COMPLETED &&
                    report.authority() == Authority.FREE &&
                    Math.abs(report.arrival().orElseThrow().state().position().x() -
                             FIXTURE.goal().position().x() - .005) < 1e-9,
                "observed arrival accepts execution tolerance without snapping");
    }
    private static void integratedSmoothing(GroundPlanner planner) {
        try (var parent = root(false);
             var child = parent.forRequest(
                 navigation(false), controls().smoothing(builtinSmoothing()).build(), LIMITS);
             var plan = open(planner, child, new GroundContract.Host(.5))) {
            finish(plan, Status.READY);
            child.close();
            parent.close();
            var sequence = plan.smoothingRevision().orElseThrow();
            var output = new Revision(sequence.identity(), sequence.revision() + 1);
            var input = new PlanSmoothing.Input(sequence, new Revision(70, 1), output, List.of(0L),
                                                List.of(), true, 1 << 18, 8192);
            var result = plan.smooth(input);
            require(result.status() == Status.READY && result.committed() &&
                        result.completedPasses() == 2 &&
                        plan.smoothingRevision().orElseThrow().equals(output),
                    "both request passes publish on the retained plan: " + result);
            driveToObservedArrival(plan);
        }
        System.out.println("PASS Java request sections: built-in smoothing and observed arrival");
    }
    private static void smoothing(GroundPlanner planner) {
        var smooth = new PlanSmoothing.Settings(
            List.of(PlanSmoothing.Strategy.HOST),
            new PlanSmoothing.Limits(1, 4096, 16, 8, 4, 8, 65536, 65536), Optional.empty());
        try (var parent = root(false);
             var child =
                 parent.forRequest(navigation(false), controls().smoothing(smooth).build(), LIMITS);
             var plan = open(planner, child, new GroundContract.Host(.5))) {
            finish(plan, Status.READY);
            child.close();
            var sequence = plan.smoothingRevision().orElseThrow();
            var input =
                new PlanSmoothing.Input(sequence, new Revision(70, 1),
                                        new Revision(sequence.identity(), sequence.revision() + 1),
                                        List.of(0L), List.of(), false, 1 << 18, 1024);
            int[] calls = {0};
            var result = plan.smooth(input, (pass, work) -> {
                calls[0]++;
                while (pass.inspect().position() < pass.inspect().phases())
                    require(pass.keep() == Status.READY, "native keep");
                return new SmoothingPass.Result(Status.READY, 0);
            });
            require(result.status() == Status.READY && result.committed() && calls[0] == 1,
                    "request smoothing reaches selected native host strategy: " + result +
                        ", calls=" + calls[0]);
        }
    }
    private static final class View implements GroundHost {
        final GroundContract.Host floor = new GroundContract.Host(.5);
        boolean blocked;
        @Override
        public Sample sample(int polygon, Vec3 point, long work) {
            return floor.sample(polygon, point, work);
        }
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long work) {
            var result = floor.validate(body, phase, bounds, work);
            return blocked && result.status() == Status.READY
                ? new Validation(Status.COLLISION, result.work())
                : result;
        }
    }
    private static NavigationSession.Report finish(GroundSession session, Status expected) {
        var report = session.report();
        for (int i = 0; i < 128 && report.plan().status() == Status.PLANNING; ++i)
            report = session.advance(64);
        require(report.plan().status() == expected, "session " + expected + ": " + report);
        return report;
    }
    private static void repair(GroundPlanner planner) {
        for (var strategy : IncrementalStrategy.values()) {
            var builder =
                ProfileRequestContract.builder()
                    .requestPolicy(ALL)
                    .movementRequestPolicy(new MovementRequest.Policy(false, true, false))
                    .repair(new NavigationProfile.RepairSettings(
                        new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1));
            var sections = controls().incremental(new Incremental(strategy, 1 << 22, 1024)).build();
            try (var parent = ProfileRequestContract.root(builder);
                 var child = parent.forRequest(
                     navigation(true), sections,
                     MovementRequestContract.costOverride("surface", new Revision(3, 2)), LIMITS)) {
                var first = new View();
                var live = new View();
                try (var session = ProfileRequestContract.chain(planner, child)
                                       .openSession(FIXTURE.request(),
                                                    new NavigationProfile.SessionRevisions(
                                                        new Revision(30, 1), new Revision(31, 1)),
                                                    first, live::validate,
                                                    AttemptLimits.from(FIXTURE.limits()))) {
                    child.close();
                    parent.close();
                    require(finish(session, Status.READY).plan().cost() == 0 &&
                                session.phase(0).orElseThrow().model().equals(new Revision(3, 2)),
                            "resolved repair model " + strategy);
                    var range = session.canonicalRange().orElseThrow();
                    require(range.states() > 1 && range.states() <= 1024,
                            "repair must exceed parent's old one-state cap");
                    var ids = new long[Math.toIntExact(range.states())];
                    for (int i = 0; i < ids.length; ++i)
                        ids[i] = i;
                    var blocked = new View();
                    blocked.blocked = true;
                    var closed = session.repair(
                        new NavigationSession.Change(new Revision(30, 1), new Revision(31, 1),
                                                     new Revision(31, 2), new Revision(2, 2),
                                                     new Revision(1, 2), 4_000_000, 4096),
                        ids, blocked::validate);
                    require(closed.committed() &&
                                session.report().liveWorld().equals(new Revision(1, 1)),
                            "planning snapshot distinct from current world");
                    live.blocked = true;
                    require(session.publishWorld(new Revision(1, 2)) == Status.READY,
                            "publish blocked observation");
                    finish(session, Status.NO_PATH);
                    live.blocked = false;
                    require(session.publishWorld(new Revision(1, 3)) == Status.READY,
                            "publish reopened observation");
                    var reopened = session.repair(
                        new NavigationSession.Change(new Revision(30, 1), new Revision(31, 2),
                                                     new Revision(31, 3), new Revision(2, 3),
                                                     new Revision(1, 3), 4_000_000, 4096),
                        ids, first::validate);
                    require(reopened.committed() &&
                                finish(session, Status.READY).plan().cost() == 0,
                            "changed resource quota and solver survive real repair " + strategy);
                }
            }
        }
    }
    private static void compositions(GroundPlanner planner, Path library) throws IOException {
        repair(planner);
        VolumeContract.sectionRequestProfile(basic(), Status.READY);
        MixedContract.sectionRequestProfile(basic(), Status.READY);
        var blocked = controls().sequence(new Sequence(0, 32768, 65536)).build();
        VolumeContract.sectionRequestProfile(blocked, Status.MEMORY_LIMIT);
        MixedContract.sectionRequestProfile(blocked, Status.MEMORY_LIMIT);
        OrientedFollowingContract.sectionRequestProfile(planner);
        OrientedFollowingContract.sectionRequestAvoidance(planner, VolumePlanner.load(library));
    }
    static PlanningException failed(Runnable action, Status expected) {
        try {
            action.run();
            throw new AssertionError("expected " + expected);
        } catch (PlanningException error) {
            require(error.report().status() == expected,
                    "expected " + expected + ": " + error.report());
            error.sectionRequestReport().ifPresent(
                report
                -> require(report.configuration().isEmpty() && report.repair().isEmpty(),
                           "no partial configuration"));
            return error;
        }
    }
    static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
