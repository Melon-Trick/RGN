// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.regional.NativeRegionalWorld;
import rgn.internal.jni.navigation.regional.RegionalAnchor;
import rgn.internal.jni.navigation.regional.RegionalPort;
import rgn.internal.jni.navigation.regional.RegionalRequest;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.movement.State;
import rgn.movement.Observation;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Real regional windows, host effects and bounded allocator captures after staging. */
public final class JniRegionalPlanContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), EXECUTION = new Revision(500, 1);
    private static final Rotation IDENTITY = new Rotation.Cardinal(
        Rotation.Axis.POSITIVE_X, Rotation.Axis.POSITIVE_Y, Rotation.Axis.POSITIVE_Z);
    private static final NativeRegionalWorld.Limits LIMITS = new NativeRegionalWorld.Limits(
        new NativePlan.Limits(WORK, BYTES, BYTES), BYTES, BYTES, BYTES);
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static Revision region(int index) { return new Revision(100 + index, 1); }
    private static final class Source implements MovementSource {
        final Revision revision;
        final double offset;
        Source(int index) {
            revision = region(index);
            offset = 2 * index;
        }
        public Revision revision() { return revision; }
        public Node state(long id, Context context) {
            context.consume(1);
            return new Node(id >= 0 && id <= 2 ? Availability.READY : Availability.INVALID,
                            id >= 0 && id <= 2
                                ? Optional.of(JniMovementSourceContract.state(offset + id))
                                : Optional.empty());
        }
        Transition edge(long from) {
            return new Transition(from, from + 1, from, 0,
                                  new MovementModel.Request(
                                      JniMovementSourceContract.state(offset + from),
                                      JniMovementSourceContract.state(offset + from + 1), BODY, 1));
        }
        public Availability expand(long id, Sink sink, Context context) {
            context.consume(1);
            if (id < 0 || id > 2)
                return Availability.INVALID;
            if (id < 2)
                sink.offer(edge(id));
            return Availability.READY;
        }
        public Lookup describe(long action, Context context) {
            context.consume(1);
            return new Lookup(action >= 0 && action < 2 ? Availability.READY : Availability.INVALID,
                              action >= 0 && action < 2 ? Optional.of(edge(action))
                                                        : Optional.empty());
        }
    }
    private static final class Fixture implements AutoCloseable, NativeRegionalWorld.Provider {
        final NativeCatalogue models;
        final MovementModel portModel =
            NativeModel
                .declared(new Revision(4, 1), JniModelOwnersContract.description(false), null,
                          new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
                .model()
                .orElseThrow();
        final NativeProfile profile = JniMovementSourceContract.profile("rgn.astar");
        final NativeRegistries registries =
            NativeRegistries.integrated(BYTES).registries().orElseThrow();
        final JniSessionContract.World host = new JniSessionContract.World();
        final NativeRegionalWorld world;
        int loads;
        QueryContext borrowed;
        RuntimeException error;
        Runnable nested;
        boolean stale, missing, overdraw, allocateTooMuch, changeWorld;
        NativeContext.SourceLimits sourceLimits =
            new NativeContext.SourceLimits(BYTES, BYTES, BYTES);
        Fixture() { this(BYTES); }
        Fixture(long sharedBytes) {
            models =
                NativeCatalogue
                    .create(new Revision(90, 1),
                            List.of(new MovementCatalogue.Entry(
                                "host",
                                new MovementCatalogue.Declared(
                                    new Revision(4, 1), JniModelOwnersContract.description(false)),
                                new MovementCatalogue.Generation(.1, List.of(1.)))),
                            new NativeCatalogue.Limits(8, 4096, 8, BYTES, BYTES, WORK, BYTES))
                    .catalogue()
                    .orElseThrow();
            world = NativeRegionalWorld.create(host, BYTES, sharedBytes).world().orElseThrow();
        }
        public NativeRegionalWorld.Load load(Revision requested, QueryContext context) {
            loads++;
            borrowed = context;
            context.consume(1);
            if (nested != null)
                nested.run();
            if (error != null)
                throw error;
            if (overdraw)
                context.consume(context.remainingWork() + 1);
            if (allocateTooMuch)
                try {
                    context.allocate(BYTES * 2, 8);
                } catch (IllegalStateException ignored) {
                }
            if (changeWorld)
                host.revision = new Revision(7, 3);
            if (missing)
                return new NativeRegionalWorld.Load(Availability.MISSING_DATA, Optional.empty());
            int index = (int)requested.identity() - 100;
            var source = new Source(stale ? index + 1 : index);
            var data = new NativeRegionalWorld.Region(
                source, models,
                new Bounds(new Vec3(2 * index - 1, -1, -1), new Vec3(2 * index + 3, 1, 1)),
                new Vec3(0, 0, 0), IDENTITY, Optional.empty(), Optional.empty(), sourceLimits);
            return new NativeRegionalWorld.Load(Availability.READY, Optional.of(data));
        }
        RegionalRequest request(int index) {
            return new RegionalRequest(new RegionalAnchor(region(index), 0),
                                       new RegionalAnchor(region(index), 2), Optional.empty(), BODY,
                                       new Revision(300 + index, 1));
        }
        NativePlan.Build open(int index, NativeRegionalWorld.Limits limits) {
            return world.open(profile, registries, request(index), this, limits);
        }
        NativePlan open(int index) {
            var result = open(index, LIMITS);
            require(result.plan().isPresent(), "open " + result.report());
            return result.plan().orElseThrow();
        }
        NativePlan passage(int index) {
            var request = new RegionalRequest(new RegionalAnchor(region(index), 0),
                                              new RegionalAnchor(region(index + 1), 0),
                                              Optional.of(new RegionalPort(1, 0, portModel, 1)),
                                              BODY, new Revision(400 + index, 1));
            var built = world.open(profile, registries, request, this, LIMITS);
            require(built.plan().isPresent(), "passage open " + built.report());
            return built.plan().orElseThrow();
        }
        void retireInputs() {
            portModel.close();
            models.close();
            profile.close();
            registries.close();
            world.close();
        }
        public void close() { retireInputs(); }
    }
    private static NativePlan.Report ready(NativePlan plan) {
        var report = plan.report();
        for (int step = 0; report.status() == Status.PLANNING && step < 32; step++)
            report = plan.advance(1024);
        require(report.status() == Status.READY, "actual regional preparation " + report);
        return report;
    }
    private static void admit(NativePlan plan) {
        var result = plan.admit(EXECUTION);
        require(result.committed() && result.status() == Status.READY,
                "regional admission " + result);
    }
    private static ExecutionDriver driver() {
        return new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
    }
    private static NativeRegionalWorld.Limits limits(long work, long load, long provider,
                                                     long callback) {
        return new NativeRegionalWorld.Limits(new NativePlan.Limits(work, BYTES, BYTES), load,
                                              provider, callback);
    }
    private static void composition() {
        try (var fixture = new Fixture(); var plan = fixture.open(0)) {
            require(fixture.loads == 1 && plan.regionalResidentBytes() > 0,
                    "one actual region window");
            ready(plan);
            require(plan.sequence().orElseThrow().phases() == 2, "two actual phases");
            admit(plan);
            var driver = driver();
            JniExecutionContract.finish(plan, driver);
            require(driver.current.state().position().x() == 2 &&
                        fixture.world.residentBytes() == 0,
                    "actual local journey releases regional payload");
        }
        try (var fixture = new Fixture();
             var model =
                 NativeModel
                     .declared(new Revision(4, 1), JniModelOwnersContract.description(false), null,
                               new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
                     .model()
                     .orElseThrow()) {
            var input = new RegionalRequest(
                new RegionalAnchor(region(0), 0), new RegionalAnchor(region(2), 2),
                Optional.of(new RegionalPort(2, 0, model, 2)), BODY, new Revision(399, 1));
            var built =
                fixture.world.open(fixture.profile, fixture.registries, input, fixture, LIMITS);
            require(built.plan().isPresent(), "two region native port " + built.report());
            try (var plan = built.plan().orElseThrow()) {
                require(fixture.loads == 2, "two region acquisitions");
                model.close();
                fixture.retireInputs();
                ready(plan);
                require(plan.sequence().orElseThrow().phases() == 5,
                        "native port joins two real sources");
                admit(plan);
                var driver = driver();
                JniExecutionContract.finish(plan, driver);
                require(driver.current.state().position().x() == 6,
                        "cross region model applied physically");
            }
        }
    }
    private static void contracts() {
        try (var fixture = new Fixture()) {
            var input = new RegionalRequest(new RegionalAnchor(region(0), Long.MIN_VALUE),
                                            new RegionalAnchor(region(0), 2), Optional.empty(),
                                            BODY, new Revision(399, 1));
            var built =
                fixture.world.open(fixture.profile, fixture.registries, input, fixture, LIMITS);
            require(built.plan().isEmpty() &&
                        built.report().problem().source() == Availability.NUMERIC_RANGE &&
                        fixture.loads == 0,
                    "joined IDs outside the native bit domain refuse before loading");
        }
        try (var first = new Fixture(); var other = new Fixture(); var plan = first.passage(0);
             var successor = other.passage(1)) {
            ready(plan);
            ready(successor);
            admit(plan);
            require(plan.stageRegional(successor, new Revision(899, 1), BYTES) ==
                            MovementStatus.INVALID_INPUT &&
                        successor.sequence().isPresent() && plan.pending().command().isEmpty(),
                    "equal world revisions do not manufacture native world identity");
        }
        for (String failure : List.of("missing", "stale", "world", "collision"))
            try (var fixture = new Fixture()) {
                fixture.missing = failure.equals("missing");
                fixture.stale = failure.equals("stale");
                fixture.changeWorld = failure.equals("world");
                fixture.host.blocked = failure.equals("collision");
                var built = fixture.open(0, LIMITS);
                if (failure.equals("collision")) {
                    require(built.plan().isPresent(), "search owner before physical refusal");
                    try (var plan = built.plan().orElseThrow()) {
                        require(plan.advance(1024).status() != Status.READY &&
                                    plan.sequence().isEmpty(),
                                "collision cannot become preparation");
                    }
                } else
                    require(
                        built.plan().isEmpty() &&
                            built.report().status() ==
                                (failure.equals("missing") ? Status.MISSING_DATA : Status.STALE),
                        "explicit region refusal " + failure + " " + built.report());
                require(fixture.world.residentBytes() == 0,
                        "refused windows leave no regional payload");
            }
        try (var fixture = new Fixture(); var plan = fixture.open(0)) {
            expect(IllegalStateException.class,
                   () -> plan.stageRegional(plan, new Revision(800, 1), BYTES));
            require(plan.regionalFrontier().isEmpty(), "no fabricated frontier before authority");
            plan.cancel();
            require(plan.advance(1).status() == Status.CANCELLED, "cancelled actual planner");
        }
    }
    private static void ownership() throws Exception {
        try (var fixture = new Fixture()) {
            fixture.nested = () -> expect(IllegalStateException.class, fixture.world::close);
            var built = fixture.open(0, LIMITS);
            require(built.plan().isPresent(), "nested close refusal preserves source");
            expect(IllegalStateException.class, () -> fixture.borrowed.consume(1));
            try (var plan = built.plan().orElseThrow()) {
                fixture.retireInputs();
                ready(plan);
                admit(plan);
                JniExecutionContract.finish(plan, driver());
            }
        }
        try (var fixture = new Fixture()) {
            var original = new IllegalArgumentException("regional provider first cause");
            fixture.error = original;
            var failed = fixture.open(0, LIMITS);
            require(failed.plan().isEmpty() && failed.report().failure().orElseThrow() == original,
                    "original provider cause");
            fixture.error = null;
            try (var plan = fixture.open(0)) {
                ready(plan);
            }
            require(failed.report().failure().orElseThrow() == original,
                    "later success cannot erase old cause");
            var failure = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        fixture.open(0);
                    } catch (Throwable value) {
                        failure.set(value);
                    }
                })
                .join();
            require(failure.get() instanceof WrongThreadException,
                    "actual virtual thread confinement");
        }
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var fixture = new Fixture(); var plan = fixture.open(0)) {
                    ready(plan);
                    admit(plan);
                    JniExecutionContract.finish(plan, driver());
                } catch (Throwable value) {
                    failure.set(value);
                }
            })
            .join();
        require(failure.get() == null, "virtual thread regional owner " + failure.get());
    }
    private static void resources() {
        long control = NativeRegionalWorld.controlBytes(), provider =
                                                               NativeRegionalWorld.providerBytes();
        var refused =
            NativeRegionalWorld.create(new JniSessionContract.World(), control - 1, BYTES);
        require(refused.world().isEmpty() && refused.status() == Status.MEMORY_LIMIT,
                "world control one short");
        try (var world = NativeRegionalWorld.create(new JniSessionContract.World(), control, BYTES)
                             .world()
                             .orElseThrow()) {
            require(world.residentBytes() == 0, "exact world control no implicit detail");
        }
        try (var fixture = new Fixture()) {
            for (var bounded : List.of(
                     limits(0, BYTES, provider, BYTES), limits(WORK, 0, provider, BYTES),
                     limits(WORK, BYTES, provider - 1, BYTES), limits(WORK, BYTES, provider, 0))) {
                var built = fixture.open(0, bounded);
                require(built.plan().isEmpty() && (built.report().status() == Status.WORK_LIMIT ||
                                                   built.report().status() == Status.MEMORY_LIMIT),
                        "explicit resource refusal " + built.report());
                require(fixture.world.residentBytes() == 0, "failed load releases shared bytes");
            }
            fixture.sourceLimits = new NativeContext.SourceLimits(
                NativeContext.sourceControls().controlBytes(), BYTES, BYTES);
            try (var plan =
                     fixture.open(0, limits(WORK, BYTES, provider, BYTES)).plan().orElseThrow()) {
                ready(plan);
            }
            fixture.sourceLimits = new NativeContext.SourceLimits(
                NativeContext.sourceControls().controlBytes() - 1, BYTES, BYTES);
            require(fixture.open(0, LIMITS).report().status() == Status.MEMORY_LIMIT,
                    "source control one short");
            fixture.sourceLimits = new NativeContext.SourceLimits(BYTES, BYTES, BYTES);
            fixture.overdraw = true;
            require(fixture.open(0, LIMITS).report().status() == Status.WORK_LIMIT,
                    "ignored overdraw latched");
            fixture.overdraw = false;
            fixture.allocateTooMuch = true;
            require(fixture.open(0, LIMITS).report().status() == Status.MEMORY_LIMIT,
                    "ignored scratch refusal latched");
            fixture.allocateTooMuch = false;
            try (var plan = fixture.open(0)) {
                ready(plan);
            }
            require(fixture.world.residentBytes() == 0,
                    "new explicit load reuses unchanged aggregate cap");
        }
        try (var fixture = new Fixture(0)) {
            require(fixture.open(0, LIMITS).report().status() == Status.MEMORY_LIMIT,
                    "aggregate shared cap preserved");
            require(fixture.world.residentBytes() == 0,
                    "failed aggregate capture leaves no payload");
        }
    }
    private static void settle(NativePlan plan, ExecutionDriver driver,
                               NativeExecution.Command command) {
        JniExecutionContract.snapshot(
            plan.acknowledge(JniExecutionContract.apply(plan, driver, command)));
    }
    private static void consumers() {
        long referencePeak = -1;
        for (int count : List.of(4, 12))
            try (var fixture = new Fixture(); var plan = fixture.passage(0)) {
                ready(plan);
                admit(plan);
                var driver = driver();
                long maximum = 0, previousWork = 0;
                for (int index = 1; index < count; index++) {
                    var permit = new Revision(800 + index, 1);
                    State expectedFrontier;
                    try (var successor = fixture.passage(index)) {
                        ready(successor);
                        expectedFrontier = successor.sequence().orElseThrow().initial();
                        long aggregate =
                            plan.regionalResidentBytes() + successor.regionalResidentBytes();
                        require(plan.stageRegional(successor, permit, aggregate - 1) ==
                                    MovementStatus.MEMORY_LIMIT,
                                "one byte short staged aggregate");
                        require(successor.sequence().isPresent(),
                                "refused transfer preserves proposal");
                        var staged = plan.stageRegional(successor, permit, aggregate);
                        require(staged == MovementStatus.READY,
                                "real successor transfer " + index + " " + staged);
                        maximum = Math.max(maximum, fixture.world.residentBytes());
                    }
                    // The consumed successor is already closed. Its sequence allocator
                    // must stay live until native retirement, not until this Java scope.
                    for (int step = 0; plan.regionalFrontier().isEmpty() && step < 32; step++) {
                        var command =
                            JniExecutionContract.command(plan.propose(driver.current, .25));
                        require(command.kind() != CommandKind.INTERRUPT,
                                "regional motion remains viable");
                        if (index == 1 && step == 1) {
                            var applied = JniExecutionContract.apply(plan, driver, command);
                            var unknown = new NativeExecution.Receipt(
                                command.execution(), command.sequence(), Disposition.UNKNOWN,
                                Issue.NONE, MovementStatus.READY, MovementRefusal.NONE,
                                Optional.empty(), Optional.empty(), Optional.empty(),
                                Optional.empty(), Optional.empty());
                            require(JniExecutionContract.snapshot(plan.acknowledge(unknown))
                                            .authority() == Authority.UNKNOWN,
                                    "unknown receipt preserves staged resources and authority");
                            expect(IllegalStateException.class, plan::close);
                            require(plan.propose(driver.current, .25).command().isEmpty() &&
                                        plan.pending().command().orElseThrow().equals(command),
                                    "no implicit replay of applied regional effect");
                            JniExecutionContract.snapshot(plan.acknowledge(applied));
                        } else
                            settle(plan, driver, command);
                    }
                    var frontier = plan.regionalFrontier().orElseThrow();
                    require(frontier.permit().equals(permit) && driver.current.owner().isPresent(),
                            "settled retained frontier");
                    NativeExecution.Result proposed;
                    Revision selectedPermit = permit;
                    if (index == 1) {
                        // Explicit host disturbance within the public profile's 1e-6
                        // boundary tolerance. Renewal must reprepare from this real
                        // observed state; reusing the old permit would be invalid.
                        var before = driver.current;
                        var state = before.state();
                        driver.current = new Observation(
                            before.body(), before.source(), before.version() + 1, before.time(),
                            new State(state.position().add(new Vec3(1e-8, 0, 0)), state.velocity(),
                                      state.support(), state.hostState()),
                            before.owner());
                    }
                    if (!driver.current.state().equals(expectedFrontier)) {
                        selectedPermit = new Revision(permit.identity(), permit.revision() + 1);
                        proposed = plan.proposeRegionalContinuation(driver.current, selectedPermit);
                    } else
                        proposed = plan.propose(driver.current, .25);
                    require(proposed.command().isPresent(), "regional continuation " + proposed);
                    var transition = JniExecutionContract.command(proposed);
                    require(
                        transition.kind() == CommandKind.TRANSITION &&
                            transition.regionalContinuation().orElseThrow().equals(
                                selectedPermit) &&
                            transition.candidate().phase().initial().equals(driver.current.state()),
                        "actual protected transition from observed frontier");
                    settle(plan, driver, transition);
                    long work = JniExecutionContract.snapshot(plan.execution()).work();
                    require(work >= previousWork, "authority grant never reset by successor");
                    previousWork = work;
                }
                JniExecutionContract.finish(plan, driver);
                require(Math.abs(driver.current.state().position().x() - 2 * count) < 1e-9 &&
                            plan.regionalResidentBytes() == 0,
                        "long rolling arrival and detail release");
                plan.close();
                require(fixture.world.residentBytes() == 0,
                        "all consumed plan/sequence allocators retire");
                if (referencePeak < 0)
                    referencePeak = maximum;
                require(maximum == referencePeak,
                        "shared payload peak stays constant across route lengths");
                System.out.println("regional windows " + count + " peak shared bytes " + maximum);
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
        System.out.println("JNI regional plan " + args[1] + " passed");
    }
}
