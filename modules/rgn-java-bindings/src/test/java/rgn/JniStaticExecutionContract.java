// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.execution.NativeStop;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.search.FactoryValues.Selection;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementWorld;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.search.SearchRegistry;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Static plans retain the actual original grant and one nonmovable native authority. */
public final class JniStaticExecutionContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), EXECUTION = new Revision(500, 1);
    private static final NativeFollowing.PreparationLimits PREPARATION =
        new NativeFollowing.PreparationLimits(WORK, BYTES, BYTES);
    private static final NativeExecution.SamplingLimits SAMPLING =
        new NativeExecution.SamplingLimits(64, BYTES);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static NativeRegistry registry() {
        return NativeRegistry
            .create(new NativeRegistry.Setup(16, 4096, BYTES, BYTES, BYTES, WORK, BYTES))
            .registry()
            .orElseThrow();
    }
    private static void ready(NativePlan plan) {
        var report = plan.report();
        for (int i = 0; report.status() == Status.PLANNING && i < 32; i++)
            report = plan.advance(1024);
        require(report.status() == Status.READY, "ready static plan " + report);
    }
    private static ExecutionDriver driver() {
        var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
        driver.acceptRetarget = true;
        return driver;
    }
    private static void admitted(NativeExecution.Admission value) {
        require(value.status() == Status.READY && value.committed() && value.controlBytes() == 0 &&
                    value.failure().isEmpty(),
                "static transfer " + value);
    }
    private static final class Fixture implements AutoCloseable {
        final NativeContext context =
            JniMovementSourceContract.context(new JniFollowingContract.Host());
        final NativeProfile profile;
        final NativeAgentRequest request;
        final NativePlan plan;
        final Revision guide;
        Fixture(boolean following, boolean oriented, MovementWorld world,
                Optional<NativeChoice> program, long work) {
            profile = following ? JniFollowingContract.profile(
                                      program.isPresent() ? "" : "rgn.seek", oriented, program)
                                : JniMovementSourceContract.repairProfile("rgn.lpastar");
            request = context.agent(BODY, BYTES)
                          .request()
                          .orElseThrow()
                          .usingProfile(profile)
                          .in(world)
                          .from(JniMovementSourceContract.state(0))
                          .goal(JniMovementSourceContract.state(3));
            var opened =
                request.open(new Revision(17, 1), new NativePlan.Limits(work, BYTES, BYTES));
            require(opened.plan().isPresent(), "static owner " + opened.report());
            plan = opened.plan().orElseThrow();
            request.close();
            profile.close();
            context.close();
            ready(plan);
            guide = plan.sequence().orElseThrow().revision();
        }
        Fixture(boolean following, boolean oriented, MovementWorld world) {
            this(following, oriented, world, Optional.empty(), WORK);
        }
        NativeFollowing.Input input(Optional<NativeFollowing.Source> source) {
            return new NativeFollowing.Input(guide, new Revision(700, 1), new Revision(701, 1),
                                             List.of(0L), List.of(), source);
        }
        NativeFollowing.Result follow(NativeRegistry registry,
                                      Optional<NativeFollowing.Source> source,
                                      NativeFollowing.PreparationLimits limits) {
            return plan.follow(registry, EXECUTION, input(source), limits);
        }
        NativeFollowing.Result follow(NativeRegistry registry) {
            return follow(registry, Optional.empty(), PREPARATION);
        }
        @Override
        public void close() {
            plan.close();
            request.close();
            profile.close();
            context.close();
        }
    }
    private static void journey(NativeExecution.Owner owner, ExecutionDriver driver,
                                double destination) {
        JniExecutionContract.begin(owner, driver);
        var arrival = JniExecutionContract.finish(owner, driver);
        require(arrival.authority() == Authority.FREE &&
                    driver.current.state().position().x() == destination,
                "actual static arrival " + arrival);
    }
    private static void composition() {
        try (var fixture = new Fixture(false, false, new JniSessionContract.World())) {
            require(fixture.plan.execution().execution().isEmpty() &&
                        fixture.plan.pending().command().isEmpty(),
                    "no authority before admission");
            long planning = fixture.plan.report().work();
            admitted(fixture.plan.admit(EXECUTION));
            require(fixture.plan.maximumSamplingBytes() == BYTES &&
                        fixture.plan.regionalResidentBytes() == 0 &&
                        fixture.plan.regionalFrontier().isEmpty() &&
                        fixture.plan.regionalStop().isEmpty(),
                    "shared owner exposes real settings and nonregional execution facts");
            require(fixture.plan.sequence().isEmpty(), "one-time real sequence transfer");
            require(JniExecutionContract.snapshot(fixture.plan.execution()).work() >= planning,
                    "original grant not reset");
            var driver = driver();
            var proposal = fixture.plan.propose(driver.current, .25);
            var begin = JniExecutionContract.command(proposal);
            require(driver.effects == 0 && begin.kind() == CommandKind.BEGIN,
                    "proposal is no effect");
            expect(IllegalStateException.class, fixture.plan::close);
            require(fixture.plan.propose(driver.current, .25).command().isEmpty() &&
                        fixture.plan.pending().command().orElseThrow().equals(begin),
                    "no hidden replay");
            JniExecutionContract.snapshot(
                fixture.plan.acknowledge(JniExecutionContract.apply(fixture.plan, driver, begin)));
            JniExecutionContract.finish(fixture.plan, driver);
            require(fixture.plan.admit(new Revision(501, 1)).status() ==
                        Status.AUTHORITY_UNRESOLVED,
                    "terminal slot is never overwritten");
        }
        for (boolean oriented : List.of(false, true))
            try (var registry = registry();
                 var fixture = new Fixture(true, oriented,
                                           oriented ? new JniFollowingContract.World()
                                                    : new JniSessionContract.World())) {
                long planning = fixture.plan.report().work();
                var result = fixture.follow(registry);
                admitted(result.admission());
                var policy = result.following().orElseThrow();
                require(policy.input().equals(fixture.guide) &&
                            policy.permissions().equals(new Revision(700, 1)) &&
                            policy.policy().equals(new Revision(701, 1)) &&
                            policy.detail() == MovementStatus.READY && policy.work() > 0 &&
                            result.admission().work() >= policy.work(),
                        "native static following report " + result);
                require(fixture.plan.report().work() == planning,
                        "preparation uses separate grant");
                journey(fixture.plan, driver(), 3);
                var repeated = fixture.plan.follow(registry, new Revision(501, 1),
                                                   fixture.input(Optional.empty()), PREPARATION);
                require(repeated.admission().status() == Status.AUTHORITY_UNRESOLVED &&
                            !repeated.admission().committed(),
                        "follow cannot replace terminal slot");
            }
    }
    private static void contracts() {
        try (var fixture = new Fixture(false, false, new JniSessionContract.World())) {
            require(fixture.plan.admit(new Revision(0, 1)).status() == Status.INVALID,
                    "reserved identity refused without transfer");
            admitted(fixture.plan.admit(EXECUTION));
            var driver = driver();
            var begin = JniExecutionContract.command(fixture.plan.propose(driver.current, .25));
            var unknown = new NativeExecution.Receipt(
                begin.execution(), begin.sequence(), Disposition.UNKNOWN, Issue.NONE,
                MovementStatus.READY, MovementRefusal.NONE, Optional.empty(), Optional.empty(),
                Optional.empty(), Optional.empty(), Optional.empty());
            require(JniExecutionContract.snapshot(fixture.plan.acknowledge(unknown)).authority() ==
                        Authority.UNKNOWN,
                    "unknown is not no effect");
            expect(IllegalStateException.class, fixture.plan::close);
            var actual = JniExecutionContract.apply(fixture.plan, driver, begin);
            JniExecutionContract.snapshot(fixture.plan.acknowledge(actual));
            require(JniExecutionContract.snapshot(fixture.plan.acknowledge(actual)).event() ==
                        Event.IGNORED,
                    "duplicate receipt ignored");
            var advance = JniExecutionContract.command(fixture.plan.propose(driver.current, .25));
            require(advance.kind() == CommandKind.ADVANCE, "advance pending");
            fixture.plan.requestInterruption();
            require(fixture.plan.pending().command().orElseThrow().equals(advance),
                    "interruption cannot replace pending effect");
            JniExecutionContract.snapshot(fixture.plan.acknowledge(
                JniExecutionContract.apply(fixture.plan, driver, advance)));
            JniExecutionContract.stop(fixture.plan, driver);
        }
        try (var registry = registry();
             var fixture = new Fixture(true, true, new JniSessionContract.World())) {
            var refused = fixture.follow(registry);
            require(!refused.admission().committed() &&
                        refused.following().orElseThrow().detail() == MovementStatus.UNSUPPORTED &&
                        fixture.plan.sequence().isPresent(),
                    "no fake oriented world");
        }
        var world = new JniFollowingContract.World();
        try (var registry = registry(); var fixture = new Fixture(true, true, world)) {
            admitted(fixture.follow(registry).admission());
            var original = new IllegalArgumentException("first static physical cause");
            world.error = original;
            var result = fixture.plan.propose(driver().current, .25);
            require(result.command().isEmpty() && result.failure().orElseThrow() == original &&
                        result.execution().orElseThrow().authority() == Authority.FREE,
                    "host failure before effect " + result);
        }
    }
    private static void ownership() throws Exception {
        try (var search = NativeRegistries
                              .custom(new SearchRegistry.Limits(8, 4096, WORK, BYTES, BYTES, 8),
                                      new SearchRegistry.DelegationLimits(16, 4, 128), BYTES)
                              .registries()
                              .orElseThrow()) {
            var proxy = new JniSearchFactoriesContract.Proxy("rgn.astar");
            require(search.add("host.captured", proxy).status() == Status.READY,
                    "custom static algorithm registered");
            try (var context = JniMovementSourceContract.context(
                     new JniFollowingContract.Host(),
                     new Selection(Optional.of(search), Optional.empty()));
                 var profile = JniMovementSourceContract.profile("host.captured");
                 var request = context.agent(BODY, BYTES).request().orElseThrow()) {
                request.usingProfile(profile)
                    .in(new JniSessionContract.World())
                    .from(JniMovementSourceContract.state(0))
                    .goal(JniMovementSourceContract.state(3));
                try (
                    var plan =
                        request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES))
                            .plan()
                            .orElseThrow()) {
                    require(proxy.creates == 1 && proxy.advances == 0 && proxy.closes == 0,
                            "actual query exists but has never advanced");
                    request.close();
                    profile.close();
                    context.close();
                    search.close();
                    ready(plan);
                    require(proxy.advances > 0, "retained native query invokes custom algorithm");
                    admitted(plan.admit(EXECUTION));
                    journey(plan, driver(), 3);
                }
                require(proxy.closes == 1, "query retires once after all original roots");
            }
        }
        var world = new JniFollowingContract.World();
        try (var registry = registry(); var fixture = new Fixture(true, true, world)) {
            admitted(fixture.follow(registry).admission());
            fixture.context.close();
            fixture.profile.close();
            fixture.request.close();
            registry.close();
            world.nested = () -> expect(IllegalStateException.class, fixture.plan::close);
            var driver = driver();
            JniExecutionContract.begin(fixture.plan, driver);
            try (var engagement = fixture.plan.engagement(BYTES).engagement().orElseThrow()) {
                expect(IllegalStateException.class, fixture.plan::close);
                JniExecutionContract.stop(fixture.plan, driver);
                try (var stop = fixture.plan.stopped(BYTES).stop().orElseThrow()) {
                    fixture.plan.close();
                    require(stop.inspect().observation().equals(driver.current),
                            "sealed stop independent of plan handle");
                    require(
                        engagement.bounds(0, .5, new NativeEngagement.Limits(64, BYTES)).status() ==
                            Status.READY,
                        "snapshot model outlives grant/world");
                }
            }
            expect(IllegalStateException.class, () -> world.borrowed.consume(1));
            expect(IllegalStateException.class, () -> world.trajectory.bounds(0, 1));
        }
        var failure = new AtomicReference<Throwable>();
        var thread = Thread.ofVirtual().start(() -> {
            try {
                try (var fixture = new Fixture(false, false, new JniSessionContract.World())) {
                    admitted(fixture.plan.admit(EXECUTION));
                    journey(fixture.plan, driver(), 3);
                }
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        thread.join();
        require(failure.get() == null, "virtual static owner " + failure.get());
    }
    private static void resources() {
        long handleBytes;
        try (var fixture = new Fixture(false, false, new JniSessionContract.World())) {
            handleBytes = fixture.plan.report().handleBytes();
        }
        System.out.println("JNI static plan control bytes " + handleBytes);
        try (var context = JniMovementSourceContract.context(new JniFollowingContract.Host());
             var profile = JniMovementSourceContract.profile("rgn.astar");
             var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            request.usingProfile(profile)
                .in(new JniSessionContract.World())
                .from(JniMovementSourceContract.state(0))
                .goal(JniMovementSourceContract.state(3));
            var refused = request.open(new Revision(17, 1),
                                       new NativePlan.Limits(WORK, BYTES, handleBytes - 1));
            require(refused.plan().isEmpty() && refused.report().status() == Status.MEMORY_LIMIT,
                    "one byte short of the actual plan control refuses");
            var opened =
                request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, handleBytes));
            require(opened.report().handleBytes() == handleBytes && opened.plan().isPresent(),
                    "exact actual plan control cap accepts");
            try (var plan = opened.plan().orElseThrow()) {
                request.close();
                profile.close();
                context.close();
                ready(plan);
                admitted(plan.admit(EXECUTION));
                journey(plan, driver(), 3);
            }
        }
        try (var fixture = new Fixture(false, false, new JniSessionContract.World())) {
            admitted(fixture.plan.admit(EXECUTION));
            var driver = driver();
            JniExecutionContract.begin(fixture.plan, driver);
            var advance = JniExecutionContract.command(fixture.plan.propose(driver.current, .25));
            long original = JniExecutionContract.snapshot(fixture.plan.execution()).work();
            require(fixture.plan
                            .samplePending(advance.sequence(), WORLD,
                                           new NativeExecution.SamplingLimits(0, BYTES))
                            .status() == Status.WORK_LIMIT,
                    "sampling grant refusal");
            require(fixture.plan.samplePending(advance.sequence() + 1, WORLD, SAMPLING).status() ==
                            Status.ABSENT &&
                        fixture.plan.samplePending(advance.sequence(), new Revision(7, 3), SAMPLING)
                                .status() == Status.STALE,
                    "pending/source exact identity");
            require(JniExecutionContract.snapshot(fixture.plan.execution()).work() == original &&
                        fixture.plan.pending().command().orElseThrow().equals(advance),
                    "queries do not renew/debit execution grant or apply effects");
            JniExecutionContract.snapshot(fixture.plan.acknowledge(
                JniExecutionContract.apply(fixture.plan, driver, advance)));
            JniExecutionContract.stop(fixture.plan, driver);
        }
        for (var limit : List.of(new NativeFollowing.PreparationLimits(0, BYTES, BYTES),
                                 new NativeFollowing.PreparationLimits(WORK, 0, BYTES)))
            try (var registry = registry();
                 var fixture = new Fixture(true, false, new JniSessionContract.World())) {
                var refused = fixture.follow(registry, Optional.empty(), limit);
                require(!refused.admission().committed() &&
                            (refused.admission().status() == Status.WORK_LIMIT ||
                             refused.admission().status() == Status.MEMORY_LIMIT) &&
                            fixture.plan.sequence().isPresent(),
                        "preparation/input refused before transfer " + refused);
                admitted(fixture.follow(registry).admission());
                journey(fixture.plan, driver(), 3);
            }
        for (boolean following : List.of(false, true)) {
            long planning;
            try (var baseline = new Fixture(following, false, new JniSessionContract.World())) {
                planning = baseline.plan.report().work();
            }
            try (var registry = registry();
                 var fixture = new Fixture(following, false, new JniSessionContract.World(),
                                           Optional.empty(), planning)) {
                if (following)
                    admitted(fixture.follow(registry).admission());
                else
                    admitted(fixture.plan.admit(EXECUTION));
                var driver = driver();
                var result = fixture.plan.propose(driver.current, .25);
                var state = result.execution().orElseThrow();
                require(result.command().isEmpty() && state.detail() == MovementStatus.WORK_LIMIT &&
                            state.authority() == Authority.FREE && driver.effects == 0 &&
                            state.work() <= planning,
                        "original grant cannot be renewed by large follow preparation " + result);
            }
        }
    }
    private static void consumers() {
        try (var program = JniFollowingContract.program(); var registry = registry();
             var fixture = new Fixture(true, false, new JniSessionContract.World(),
                                       Optional.of(program), WORK)) {
            int[] calls = {0};
            var source = new NativeFollowing.Source() {
                public Revision frame() { return new Revision(99, 1); }
                public NativeFollowing.Response acquire(NativeFollowing.Query query,
                                                        QueryContext context) {
                    calls[0]++;
                    context.consume(2);
                    require(query.branch() == 0, "only selected native branch");
                    var composition = new Steering.ExtendedComposition(
                        new Steering.Composition(new Steering.Target(query.guide(), null), null,
                                                 null, null, null),
                        null, null, null, OptionalDouble.empty(), null, null, null, null,
                        new Steering.CompositionSettings(OptionalDouble.empty(),
                                                         OptionalDouble.empty()));
                    return new NativeFollowing.Response(
                        NativeRegistry.Detail.READY, Optional.of(composition),
                        query.observed().body(), query.observed().source(),
                        query.observed().version(), query.epoch());
                }
            };
            program.close();
            admitted(fixture.follow(registry, Optional.of(source), PREPARATION).admission());
            journey(fixture.plan, driver(), 3);
            require(calls[0] > 0, "static source uses shared recipe binder");
        }
        try (var context = JniContextContract.context();
             var profile = JniContextContract.profile("rgn.astar");
             var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            var start = JniMovementSourceContract.state(0);
            request.usingProfile(profile)
                .in(new JniContextContract.World())
                .from(start)
                .goal(JniMovementSourceContract.state(2));
            try (var plan =
                     request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES))
                         .plan()
                         .orElseThrow()) {
                request.close();
                profile.close();
                context.close();
                ready(plan);
                admitted(plan.admit(EXECUTION));
                journey(plan, new ExecutionDriver(BODY, WORLD, start), 2);
            }
        }
        try (var geometry = JniGroundContract.imported();
             var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow();
             var profile = JniContextContract.profile(
                 "rgn.astar",
                 new MovementDescription(20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL,
                                         Contact.ENDPOINT_SUPPORT, EndpointSupport.REQUIRED,
                                         OptionalDouble.empty(), false, Optional.empty()));
             var context =
                 NativeContext
                     .ground(
                         geometry, new JniGroundContract.Sampler(),
                         new NativeContext.GroundSetup(new GroundSource(100, 1, 64, BYTES), BYTES),
                         registries,
                         new NativeContext.Limits(16, 16, 16, BYTES, BYTES, WORK, BYTES))
                     .context()
                     .orElseThrow();
             var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            var start = new State(new Vec3(1, 0, 1), new Vec3(1, 0, 0), OptionalLong.of(1), 8);
            var goal = new State(new Vec3(3, 0, 3), new Vec3(1, 0, 0), OptionalLong.of(1), 8);
            request.usingProfile(profile).in(new JniContextContract.World()).from(start).goal(goal);
            try (var plan =
                     request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES))
                         .plan()
                         .orElseThrow()) {
                request.close();
                context.close();
                profile.close();
                geometry.close();
                registries.close();
                ready(plan);
                admitted(plan.admit(EXECUTION));
                var driver = new ExecutionDriver(BODY, WORLD, start);
                JniExecutionContract.begin(plan, driver);
                JniExecutionContract.finish(plan, driver);
                require(driver.current.state().position().equals(goal.position()),
                        "native Ground static execution and receipts");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI static execution " + args[1] + " passed");
    }
}
