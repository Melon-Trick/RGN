// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Iterator;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.DoubleFunction;
import java.util.function.Supplier;
import rgn.RegionalRouteContract.DetailKind;
import rgn.geometry.Bounds;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.profile.BoundProfile;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.regional.NativeRegionalWorld;
import rgn.internal.jni.navigation.regional.NativeRegionalRouteQuery;
import rgn.internal.jni.navigation.regional.RegionalAnchor;
import rgn.internal.jni.navigation.regional.RegionalPort;
import rgn.internal.jni.navigation.regional.RegionalRequest;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.navigation.search.RawValues;
import rgn.internal.jni.navigation.regional.NativeRegionalGuide;
import java.util.ArrayList;
import rgn.internal.jni.navigation.regional.RegionalRouteAnchor;
import rgn.internal.jni.navigation.regional.RegionalRouteLink;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.SearchSpace;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.movement.MovementRefusal;
import rgn.movement.State;
import rgn.movement.Observation;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.regional.RegionalRoute;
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
    static final class Fixture implements AutoCloseable, NativeRegionalWorld.Provider {
        final List<NativeRegionalGuide> guides = new ArrayList<>();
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
        Fixture(long sharedBytes) { this(sharedBytes, false); }
        Fixture(long sharedBytes, boolean exclusiveClose) {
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
            var opened = exclusiveClose
                ? NativeRegionalWorld.createWithExclusiveClose(host, BYTES, sharedBytes)
                : NativeRegionalWorld.create(host, BYTES, sharedBytes);
            world = opened.world().orElseThrow();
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
            var request = new RegionalRequest(
                new RegionalAnchor(region(index), 0), new RegionalAnchor(region(index + 1), 0),
                Optional.of(new RegionalPort(1, 0, portModel, 1, Optional.empty())), BODY,
                new Revision(400 + index, 1));
            var built = world.open(profile, registries, request, this, LIMITS);
            require(built.plan().isPresent(), "passage open " + built.report());
            return built.plan().orElseThrow();
        }
        void retireInputs() {
            for (var guide : guides)
                guide.close();
            guides.clear();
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
    private static final Revision TOPOLOGY = new Revision(Long.MIN_VALUE + 700, 1);
    private static final long FIRST = Long.MIN_VALUE + 800, MIDDLE = FIRST + 1, GOAL = FIRST + 2;
    private static final long LOOKUP_BYTES = BYTES;
    private static final class Guide implements NativeRegionalWorld.Topology {
        final Fixture fixture;
        final boolean ports;
        Revision revision = TOPOLOGY;
        QueryContext borrowed;
        MemorySegment memory;
        int lookups;
        boolean missing, omitPort, overdraw, oversized;
        RuntimeException error;
        Runnable nested;
        Guide(Fixture fixture, boolean ports) {
            this.fixture = fixture;
            this.ports = ports;
        }
        public Revision revision() { return revision; }
        public Availability exhaustion() { return Availability.READY; }
        public Evaluation evaluate(long state, Context context) {
            context.consume(1);
            return new Evaluation(Availability.READY, state == GOAL, 0);
        }
        public Availability expand(long state, SearchSpace.Sink sink, Context context) {
            context.consume(1);
            if (state == FIRST || state == MIDDLE)
                sink.offer(new SearchSpace.Transition(state + 1, state == FIRST ? 11 : 12, 1, 0));
            return Availability.READY;
        }
        void touch(QueryContext context) {
            lookups++;
            borrowed = context;
            context.consume(1);
            if (nested != null)
                nested.run();
            if (error != null)
                throw error;
            if (overdraw)
                context.consume(context.remainingWork() + 1);
            try {
                memory = context.allocate(oversized ? BYTES * 2 : 16, 8);
            } catch (IllegalStateException ignored) { /* Native scope must retain this refusal. */
            }
        }
        public RegionalRouteAnchor anchor(long state, QueryContext context) {
            touch(context);
            if (missing)
                return new RegionalRouteAnchor(Availability.MISSING_DATA, Optional.empty());
            if (state < FIRST || state > GOAL)
                return new RegionalRouteAnchor(Availability.INVALID, Optional.empty());
            int index = (int)(state - FIRST);
            return new RegionalRouteAnchor(
                Availability.READY,
                Optional.of(new RegionalAnchor(region(ports ? index : 0), ports ? 0 : index)));
        }
        public RegionalRouteLink link(long from, long target, long action, QueryContext context) {
            touch(context);
            if ((from != FIRST && from != MIDDLE) || target != from + 1 ||
                action != (from == FIRST ? 11 : 12))
                return new RegionalRouteLink(Availability.INVALID, Optional.empty());
            return new RegionalRouteLink(
                Availability.READY,
                ports && !omitPort
                    ? Optional.of(new RegionalPort(1, 0, fixture.portModel, 1, Optional.empty()))
                    : Optional.empty());
        }
        NativeRegionalGuide copy() {
            var opened = NativeRawQuery.openStatic(
                fixture.registries, this, "rgn.astar", FIRST,
                new SearchQuery.Limits(128, 256, BYTES),
                new RawValues.Limits(WORK, 4096, BYTES, BYTES, BYTES, BYTES, 128));
            try (var query = opened.query().orElseThrow()) {
                var report = query.readStatic();
                for (int step = 0;
                     report.search().status() == SearchQuery.Phase.IN_PROGRESS && step < 16; ++step)
                    report = query.advanceStatic(32);
                require(report.search().status() == SearchQuery.Phase.FOUND,
                        "actual abstract A* route");
                var captured = NativeRegionalGuide.capture(
                    query, this, new NativeRegionalGuide.Limits(BYTES, BYTES, BYTES));
                require(captured.report().status() == Status.READY && captured.report().work() > 0,
                        "guide captured once under the original search grant");
                var copy = captured.guide().orElseThrow();
                fixture.guides.add(copy);
                require(copy.inspect().search().pathSize() == 3 &&
                            copy.inspect().terminal() == GOAL,
                        "original native guide, no Java path projection");
                return copy;
            }
        }
        NativePlan.Build open(NativeRegionalGuide guide, long index,
                              NativeRegionalWorld.Limits limits, long lookupBytes) {
            return fixture.world.openRoute(fixture.profile, fixture.registries, guide, index, BODY,
                                           new Revision(1500 + index, 1), fixture, limits,
                                           lookupBytes);
        }
        NativePlan plan(NativeRegionalGuide guide, int index) {
            var built = open(guide, index, LIMITS, LOOKUP_BYTES);
            return built.plan().orElseThrow(
                () -> new AssertionError("resolved plan " + built.report()));
        }
    }
    private static void guideComposition() {
        for (boolean ports : new boolean[] {false, true}) {
            try (var f = new Fixture()) {
                var guide = new Guide(f, ports);
                var copied = guide.copy();
                try (var plan = guide.plan(copied, 0)) {
                    require(guide.lookups == 3 && f.loads == (ports ? 2 : 1),
                            "selected native step only; no whole-guide lookup/load");
                    require(plan.regionalStop().isEmpty(), "planning is not stop evidence");
                    f.retireInputs();
                    ready(plan);
                    admit(plan);
                    var driver = driver();
                    JniExecutionContract.begin(plan, driver);
                    plan.requestInterruption();
                    var interruption =
                        JniExecutionContract.command(plan.propose(driver.current, .25));
                    require(plan.regionalStop().isEmpty(),
                            "pending interruption is not applied stop");
                    settle(plan, driver, interruption);
                    var stopped = plan.regionalStop().orElseThrow();
                    require(stopped.observation().equals(driver.current) &&
                                stopped.topologyIdentity() == TOPOLOGY.identity() &&
                                stopped.destination() == GOAL && plan.regionalResidentBytes() == 0,
                            "actual stop preserves abstract destination after window release");
                }
            }
        }
        try (var f = new Fixture(); var local = f.open(0)) {
            ready(local);
            admit(local);
            var driver = driver();
            JniExecutionContract.begin(local, driver);
            JniExecutionContract.stop(local, driver);
            require(local.regionalStop().isEmpty(),
                    "local-only window never invents a destination");
        }
    }
    private static void guideContracts() {
        try (var f = new Fixture()) {
            var guide = new Guide(f, true);
            var copied = guide.copy();
            var wrong = new Guide(f, true);
            var opened = NativeRawQuery.openStatic(
                f.registries, guide, "rgn.astar", FIRST, new SearchQuery.Limits(128, 256, BYTES),
                new RawValues.Limits(WORK, 4096, BYTES, BYTES, BYTES, BYTES, 128));
            try (var query = opened.query().orElseThrow()) {
                require(NativeRegionalGuide
                                .capture(query, guide,
                                         new NativeRegionalGuide.Limits(BYTES, BYTES, BYTES))
                                .report()
                                .status() == Status.REFUSED,
                        "no guide published before a found native result");
                for (int n = 0;
                     query.readStatic().search().status() == SearchQuery.Phase.IN_PROGRESS &&
                     n < 16;
                     ++n)
                    query.advanceStatic(32);
                require(NativeRegionalGuide
                                .capture(query, wrong,
                                         new NativeRegionalGuide.Limits(BYTES, BYTES, BYTES))
                                .report()
                                .status() == Status.INVALID,
                        "same revision cannot replace the query's actual source object");
            }
            require(guide.open(copied, 2, LIMITS, LOOKUP_BYTES).report().status() == Status.INVALID,
                    "out-of-range guide step refused");
            guide.revision = new Revision(TOPOLOGY.identity(), 2);
            require(guide.open(copied, 0, LIMITS, LOOKUP_BYTES).report().status() == Status.STALE,
                    "stale guide refused");
            guide.revision = TOPOLOGY;
            guide.missing = true;
            require(guide.open(copied, 0, LIMITS, LOOKUP_BYTES).report().status() ==
                        Status.MISSING_DATA,
                    "missing topology data stays missing");
            guide.missing = false;
            guide.omitPort = true;
            require(guide.open(copied, 0, LIMITS, LOOKUP_BYTES).report().status() == Status.INVALID,
                    "inter-region edge requires its actual port");
            require(f.loads == 0 && f.world.residentBytes() == 0,
                    "all guide refusals precede loading and retain no payload");
            guide.omitPort = false;
            f.nested = () -> guide.revision = new Revision(TOPOLOGY.identity(), 2);
            require(guide.open(copied, 0, LIMITS, LOOKUP_BYTES).report().status() == Status.STALE &&
                        f.world.residentBytes() == 0,
                    "topology changed during load cannot publish a plan");
        }
    }
    private static void guideOwnership() throws Exception {
        try (var f = new Fixture()) {
            var guide = new Guide(f, true);
            var copied = guide.copy();
            guide.nested = () -> {
                expect(IllegalStateException.class, f.world::close);
                expect(IllegalStateException.class, copied::close);
                expect(IllegalStateException.class, copied::checkOpen);
            };
            try (var plan = guide.plan(copied, 0)) {
                ready(plan);
            }
            expect(IllegalStateException.class, () -> guide.borrowed.remainingWork());
            expect(IllegalStateException.class, () -> guide.memory.get(ValueLayout.JAVA_LONG, 0));
            guide.nested = null;
            guide.error = new IllegalStateException("regional lookup failure");
            var failed = guide.open(copied, 0, LIMITS, LOOKUP_BYTES);
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.report().failure().orElseThrow() == guide.error &&
                        f.world.residentBytes() == 0,
                    "lookup original cause retained; rejected owner is retired");
            guide.error = null;
            var otherThread = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        guide.open(copied, 0, LIMITS, LOOKUP_BYTES);
                    } catch (Throwable failure) {
                        otherThread.set(failure);
                    }
                })
                .join();
            require(otherThread.get() instanceof WrongThreadException,
                    "regional owner thread enforced");
            try (var plan = guide.plan(copied, 0)) {
                ready(plan);
            }
            require(failed.report().failure().orElseThrow().getMessage().equals(
                        "regional lookup failure"),
                    "later success cannot overwrite the earlier cause");
        }
    }
    private static void guideResources() {
        try (var f = new Fixture()) {
            var guide = new Guide(f, true);
            var copied = guide.copy();
            long pathBytes = copied.inspect().residentBytes();
            long controls = NativeRegionalGuide.controlBytes();
            require(pathBytes > 0 && controls > 0, "measured native path/guide controls");
            var opened = NativeRawQuery.openStatic(
                f.registries, guide, "rgn.astar", FIRST, new SearchQuery.Limits(128, 256, BYTES),
                new RawValues.Limits(WORK, 4096, BYTES, BYTES, BYTES, BYTES, 128));
            try (var query = opened.query().orElseThrow()) {
                for (int n = 0;
                     query.readStatic().search().status() == SearchQuery.Phase.IN_PROGRESS &&
                     n < 16;
                     ++n)
                    query.advanceStatic(32);
                for (var caps :
                     List.of(new NativeRegionalGuide.Limits(pathBytes - 1, controls, BYTES),
                             new NativeRegionalGuide.Limits(pathBytes, controls - 1, BYTES)))
                    require(NativeRegionalGuide.capture(query, guide, caps).report().status() ==
                                Status.MEMORY_LIMIT,
                            "guide capture exact control/path limits, one byte short refused");
                try (var exact =
                         NativeRegionalGuide
                             .capture(query, guide,
                                      new NativeRegionalGuide.Limits(pathBytes, controls, BYTES))
                             .guide()
                             .orElseThrow()) {
                    require(exact.inspect().residentBytes() == pathBytes &&
                                exact.inspect().terminal() == GOAL,
                            "exact guide limits publish the actual native result");
                }
            }
            require(guide.open(copied, 0, LIMITS, 0).report().status() == Status.MEMORY_LIMIT &&
                        f.world.residentBytes() == 0,
                    "lookup scratch cap remains per refinement");
            try (var plan = guide.plan(copied, 0)) {
                ready(plan);
                System.out.println("route path bytes " + pathBytes + ", guide controls " +
                                   controls + ", plan controls " + plan.report().handleBytes());
            }
            guide.overdraw = true;
            require(guide.open(copied, 0, LIMITS, LOOKUP_BYTES).report().status() ==
                        Status.WORK_LIMIT,
                    "ignored lookup work refusal latched");
            guide.overdraw = false;
            guide.oversized = true;
            require(guide.open(copied, 0, LIMITS, LOOKUP_BYTES).report().status() ==
                        Status.MEMORY_LIMIT,
                    "ignored lookup scratch refusal latched");
            guide.oversized = false;
            require(guide.open(copied, 0, limits(0, BYTES, BYTES, BYTES), LOOKUP_BYTES)
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "guide conversion never renews the plan grant");
        }
        try (var f = new Fixture(0)) {
            var guide = new Guide(f, false);
            require(guide.open(guide.copy(), 0, LIMITS, LOOKUP_BYTES).report().status() ==
                            Status.MEMORY_LIMIT &&
                        f.world.residentBytes() == 0,
                    "shared aggregate cap applies to guide scratch and leaves no payload");
        }
    }
    private static void guideConsumers() {
        try (var f = new Fixture()) {
            var guide = new Guide(f, true);
            var copied = guide.copy();
            try (var plan = guide.plan(copied, 0)) {
                ready(plan);
                admit(plan);
                var driver = driver();
                var permit = new Revision(1700, 1);
                State expected;
                try (var next = guide.plan(copied, 1)) {
                    ready(next);
                    expected = next.sequence().orElseThrow().initial();
                    require(plan.stageRegional(next, permit, BYTES) == MovementStatus.READY,
                            "real guide successor staged");
                }
                f.retireInputs();
                observeStagedRoute(plan, driver, permit, expected, GOAL);
            }
        }
    }
    private static void observeStagedRoute(NativePlan plan, ExecutionDriver driver, Revision permit,
                                           State expected, long goal) {
        for (int step = 0; plan.regionalFrontier().isEmpty() && step < 32; ++step)
            settle(plan, driver, JniExecutionContract.command(plan.propose(driver.current, .25)));
        require(plan.regionalFrontier().isPresent(), "actual guide frontier reached");
        var continuation = driver.current.state().equals(expected)
                               ? plan.propose(driver.current, .25)
                               : plan.proposeRegionalContinuation(
                                     driver.current, new Revision(permit.identity(), 2));
        settle(plan, driver, JniExecutionContract.command(continuation));
        JniExecutionContract.stop(plan, driver);
        var stopped = plan.regionalStop().orElseThrow();
        require(stopped.topologyIdentity() == TOPOLOGY.identity() &&
                    stopped.destination() == goal && stopped.observation().equals(driver.current) &&
                    plan.regionalResidentBytes() == 0,
                "transferred window keeps original destination after applied stop");
    }
    private static void liveRouteConsumers() {
        long goal = 2;
        var input = new RegionalRoute.Input(TOPOLOGY, 0, goal, BODY, SearchStrategy.A_STAR, true,
                                             new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128,
                                                                      BYTES));
        try (var f = new Fixture();
             var profile = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
             var route =
                 RegionalRoute.open(input, new RegionalRouteContract.Host(false, false, 0, goal))) {
            var rows = new AtomicInteger();
            RegionalRefinement.Provider provider = (revision, bytes, work) -> {
                f.loads++;
                if (f.nested != null)
                    f.nested.run();
                return declaredRegion(revision, true, true, rows);
            };
            var window = new Revision(1750, 1);
            var physical = physicalWindow(f, profile, window, BYTES);
            var pending = refusedWindow(Status.ABSENT,
                                        () -> route.refineInWorld(0, physical, provider, f.world));
            require(pending.report().work() == 0 && f.loads == 0,
                    "a planning route never invokes the physical provider");
            var report = route.advance(32);
            require(report.status() == Status.READY, "public callbacks produce a found route");
            var nextRevision = new Revision(TOPOLOGY.identity(), TOPOLOGY.revision() + 1);
            f.nested = () -> expect(IllegalStateException.class,
                                    () -> route.publishRevision(nextRevision));
            try (var first = route.refineInWorld(0, physical, provider, f.world)) {
                f.nested = null;
                require(first.lookupWork() > 0 && !first.finalStep() &&
                            first.detailResidentBytes() > 0 &&
                            first.detailPeakBytes() >= first.detailResidentBytes() &&
                            route.report().work() == report.work() + first.lookupWork() &&
                            f.loads == 2,
                        "lookup debits the route and loads the selected two regions");
                var plan = BoundPlan.nativeValue(first.plan());
                ready(plan);
                admit(plan);
                var previous = route.report().work();
                var permit = new Revision(1790, 1);
                State expected;
                try (var second = route.refineInWorld(
                         1, physicalWindow(f, profile, new Revision(1751, 1), BYTES), provider,
                         f.world)) {
                    require(second.finalStep() && f.loads == 4 &&
                                first.lookupWork() - second.lookupWork() == report.pathSteps() &&
                                route.report().work() - previous == second.lookupWork(),
                            "the second window reuses the cached path and only charges lookup");
                    var next = BoundPlan.nativeValue(second.plan());
                    ready(next);
                    expected = next.sequence().orElseThrow().initial();
                    require(plan.stageRegional(next, permit, BYTES) == MovementStatus.READY,
                            "the existing authority stages the live successor");
                }
                var spent = new RegionalRefinement.Profiled(
                    f.host.revision, window, RegionalRouteContract.REST, profile,
                    new RegionalRefinement.WindowLimits(0, LOOKUP_BYTES, BYTES, BYTES));
                long beforeSpent = route.report().work();
                var noWork = refusedWindow(Status.WORK_LIMIT,
                                           () -> route.refineInWorld(0, spent, provider, f.world));
                require(noWork.report().work() == 0 && route.report().work() > beforeSpent &&
                            f.loads == 4,
                        "guide lookup does not renew the empty physical grant");
                require(route.publishRevision(nextRevision) == Status.READY,
                        "release the route borrow after physical opening");
                var stale = refusedWindow(
                    Status.STALE, () -> route.refineInWorld(0, physical, provider, f.world));
                require(stale.report().work() == 0 && f.loads == 4,
                        "a stale query opens no further regional windows");
                route.close();
                f.retireInputs();
                observeStagedRoute(plan, driver(), permit, expected, goal);
            }
        }
    }
    private static <T> List<T> trackRows(List<T> values, AtomicInteger reads) {
        return new AbstractList<>() {
            public int size() { return values.size(); }
            public T get(int index) {
                throw new AssertionError("regional transfer must use sequential iteration");
            }
            public Iterator<T> iterator() {
                var iterator = values.iterator();
                return new Iterator<>() {
                    public boolean hasNext() { return iterator.hasNext(); }
                    public T next() {
                        reads.incrementAndGet();
                        return iterator.next();
                    }
                };
            }
        };
    }

    private static RegionalRefinement.Load declaredRegion(Revision revision, boolean complete,
                                                            boolean connected, AtomicInteger reads) {
        return declaredRegion(revision, complete, connected, reads, JniMovementSourceContract::state);
    }
    private static RegionalRefinement.Load declaredRegion(Revision revision, boolean complete,
        boolean connected, AtomicInteger reads, DoubleFunction<State> state) {
        var offset = 2 * (revision.identity() - 100);
        var bounds = new Bounds(new Vec3(offset - 1, -1, -1), new Vec3(offset + 3, 1, 1));
        var movement = new CubicMovement(new Revision(4, 1), 20, 100, 100, 10, 0, 1, 2, 1, 3,
                                         MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                         EndpointSupport.FORBIDDEN);
        var edges = connected ? List.of(new RegionalRefinement.Edge(1, movement),
                                        new RegionalRefinement.Edge(2, movement))
                              : List.<RegionalRefinement.Edge>of();
        var nodes = List.of(
            new RegionalRefinement.Node(state.apply(offset), 0, connected ? 1 : 0),
            new RegionalRefinement.Node(state.apply(offset + 1),
                                        connected ? 1 : 0, connected ? 1 : 0),
            new RegionalRefinement.Node(state.apply(offset + 2), edges.size(), 0));
        return new RegionalRefinement.Load(Status.READY, new RegionalRefinement.Region(
            revision, bounds, trackRows(nodes, reads), trackRows(edges, reads), complete), 1);
    }

    @SuppressWarnings("unchecked")
    private static RegionalRefinement.Load pollutedRegion(Revision revision, AtomicInteger reads) {
        var region = declaredRegion(revision, true, true, reads).region();
        List<?> wrongNodes = List.of(region.edges().iterator().next());
        var nodes = (List<RegionalRefinement.Node>)wrongNodes;
        return new RegionalRefinement.Load(Status.READY, new RegionalRefinement.Region(
            revision, region.bounds(), nodes, List.of(), true), 1);
    }

    private static RegionalRefinement.Profiled physicalWindow(Fixture fixture,
                                                              NavigationProfile profile,
                                                              Revision window, long transferBytes) {
        return new RegionalRefinement.Profiled(
            fixture.host.revision, window, RegionalRouteContract.REST, profile,
            new RegionalRefinement.WindowLimits(WORK, LOOKUP_BYTES, transferBytes, BYTES));
    }

    private static PlanningException refusedWindow(Status expected,
                                                   Supplier<RegionalRefinement.Result> open) {
        try (var result = open.get()) {
            throw new AssertionError("Expected " + expected + " but opened " +
                                     result.plan().report());
        } catch (PlanningException refusal) {
            require(refusal.report().status() == expected,
                    "Expected " + expected + ", received " + refusal.report());
            return refusal;
        }
    }

    private static void declaredProvider() {
        long goal = 1;
        long transfer = 3 * 88 + 2 * 104;
        var input = new RegionalRoute.Input(TOPOLOGY, 0, goal, BODY, SearchStrategy.A_STAR, true,
                                             new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128,
                                                                      BYTES));
        var window = new Revision(1900, 1);
        var reads = new AtomicInteger();
        try (var f = new Fixture();
             var profile = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
             var route =
                 RegionalRoute.open(input, new RegionalRouteContract.Host(false, false, 0, goal))) {
            require(route.advance(32).status() == Status.READY, "guide ready for declared detail");
            var exact = physicalWindow(f, profile, window, transfer);
            refusedWindow(
                Status.MEMORY_LIMIT,
                ()
                    -> route.refineInWorld(0, physicalWindow(f, profile, window, transfer - 1),
                                           (revision, bytes, work)
                                               -> {
                                               require(bytes == transfer - 1 && work > 0,
                                                       "provider sees the real transfer cap");
                                               return declaredRegion(revision, true, true, reads);
                                           },
                                           f.world));
            require(reads.get() == 0,
                    "one byte under the transfer cap refuses before reading rows");
            refusedWindow(Status.STALE,
                          ()
                              -> route.refineInWorld(
                                  0, exact,
                                  (revision, bytes, work)
                                      -> declaredRegion(new Revision(revision.identity(),
                                                                     revision.revision() + 1),
                                                        true, true, reads),
                                  f.world));
            require(reads.get() == 0, "a stale revision is refused before transfer");
            var failure = new IllegalStateException("declared provider");
            var failed =
                refusedWindow(Status.CALLBACK_FAILURE,
                              () -> route.refineInWorld(0, exact, (revision, bytes, work) -> {
                                  throw failure;
                              }, f.world));
            require(failed.getCause() == failure,
                    "declared provider preserves the callback exception");
            var polluted = refusedWindow(
                Status.CALLBACK_FAILURE,
                ()
                    -> route.refineInWorld(
                        0, exact,
                        (revision, bytes, work) -> pollutedRegion(revision, reads), f.world));
            require(polluted.getCause() instanceof ClassCastException,
                    "erased list elements must be checked before reading their fields");
            for (boolean complete : List.of(true, false)) {
                try (var empty = route.refineInWorld(
                         0, exact,
                         (revision, bytes, work)
                             -> declaredRegion(revision, complete, false, reads),
                         f.world)) {
                    var plan = empty.plan();
                    var report = plan.report();
                    for (int i = 0; i < 32 && report.status() == Status.PLANNING; i++)
                        report = plan.advance(1024);
                    require(report.status() == (complete ? Status.NO_PATH : Status.MISSING_DATA),
                            "physical exhaustion preserves graph completeness " + report);
                }
            }
            reads.set(0);
            try (var built = route.refineInWorld(0, exact,
                                                 (revision, bytes, work)
                                                     -> declaredRegion(revision, true, true, reads),
                                                 f.world)) {
                require(built.finalStep() && reads.get() == 10 && built.detailResidentBytes() > 0,
                        "exact transfer cap reads each row once in each region " + built);
                route.close();
                var plan = BoundPlan.nativeValue(built.plan());
                ready(plan);
                var sequence = plan.sequence().orElseThrow();
                require(sequence.initial().equals(JniMovementSourceContract.state(0)) &&
                            sequence.terminal().equals(JniMovementSourceContract.state(2)) &&
                            reads.get() == 10,
                        "native preparation retains models after loading and route retirement");
                admit(plan);
            }
        }
    }
    private static RegionalGeometry.Load geometryRegion(Revision revision, DetailKind kind,
                                                         Runnable callback, boolean rotate) {
        var original = RegionalRouteContract.nativeRegion(revision, kind);
        var region = original.region();
        var source = switch (region.source()) {
            case RegionalGeometry.Ground ground -> new RegionalGeometry.Ground(
                ground.mesh(), ground.anchors(), ground.moves(), ground.edgeSpacing(),
                ground.projectionDistance(), ground.limits(), (polygon, point, work) -> {
                    callback.run();
                    return ground.sampler().sample(polygon, point, work);
                });
            case RegionalGeometry.Volume volume -> new RegionalGeometry.Volume(
                volume.domain(), volume.entry(), volume.exit(), volume.variants(), volume.moves(),
                volume.limits(), (bounds, work) -> {
                    callback.run();
                    return volume.classifier().classify(bounds, work);
                });
        };
        var placement = rotate
            ? Optional.of(new PlacementRotation(new Rotation.Cardinal(
                Rotation.Axis.POSITIVE_X, Rotation.Axis.POSITIVE_Z, Rotation.Axis.NEGATIVE_Y), 0, 0))
            : region.rotation();
        var translation = rotate ? new Vec3(region.translation().x(), 1, 0) : region.translation();
        return new RegionalGeometry.Load(original.status(), new RegionalGeometry.Region(
            region.revision(), region.bounds(), translation, placement, source), original.work());
    }

    private static void geometryProvider() {
        var limits = new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128, BYTES);
        var input = new RegionalRoute.Input(TOPOLOGY, 0, 1, BODY, SearchStrategy.A_STAR, true, limits);
        var window = new Revision(1901, 1);
        for (var first : List.of(DetailKind.GROUND, DetailKind.VOLUME)) {
            long transfer = first == DetailKind.GROUND ? 2 * 72 + 2 * 72 + 96 : 32 + 104;
            var geometryCalls = new AtomicInteger();
            var injected = new IllegalStateException("regional geometry " + first);
            try (var f = new Fixture();
                 var profile = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
                 var route = RegionalRoute.open(
                     input, new RegionalRouteContract.Host(false, false, 0, 1))) {
                require(route.advance(32).status() == Status.READY,
                        "guide ready for regional geometry");
                var exact = physicalWindow(f, profile, window, transfer);
                refusedWindow(Status.MEMORY_LIMIT,
                              ()
                                  -> route.refineGeometry(
                                      0, physicalWindow(f, profile, window, transfer - 1),
                                      (revision, bytes, work)
                                          -> geometryRegion(revision, first,
                                                            geometryCalls::incrementAndGet, false),
                                      f.world));
                require(geometryCalls.get() == 0,
                        "one byte below the geometry transfer cap refuses before host geometry");
                refusedWindow(
                    Status.WORK_LIMIT,
                    () -> route.refineGeometry(0, exact, (revision, bytes, work) -> {
                        var loaded = geometryRegion(revision, first, geometryCalls::incrementAndGet, false);
                        return new RegionalGeometry.Load(loaded.status(), loaded.region(), work + 1);
                    }, f.world));
                require(geometryCalls.get() == 0,
                        "the provider cannot replenish the preparation grant");
                var failed = refusedWindow(
                    Status.CALLBACK_FAILURE,
                    ()
                        -> route.refineGeometry(
                            0, exact,
                            (revision, bytes, work) -> geometryRegion(revision, first, () -> {
                                throw injected;
                            }, false), f.world));
                require(failed.getCause() == injected,
                        "geometry preserves the original sampler/classifier exception");
                for (var last : first == DetailKind.GROUND ? List.of(first, DetailKind.VOLUME) : List.of(first)) {
                    geometryCalls.set(0);
                    try (var built = route.refineGeometry(
                             0, exact,
                             (revision, bytes, work)
                                 -> geometryRegion(
                                     revision, revision.equals(region(0)) ? first : last,
                                     geometryCalls::incrementAndGet,
                                     last == DetailKind.VOLUME && revision.equals(region(1))),
                             f.world)) {
                        require(built.finalStep() && built.detailResidentBytes() > 0 &&
                                    built.detailPeakBytes() >= built.detailResidentBytes() &&
                                    geometryCalls.get() > 0,
                                "prepared geometry uses the window quota " + built);
                        var plan = BoundPlan.nativeValue(built.plan());
                        int calls = geometryCalls.get();
                        ready(plan);
                        var sequence = plan.sequence().orElseThrow();
                        var terminal = sequence.terminal();
                        var expected = RegionalRouteContract.tileState(2.5, last);
                        require(sequence.initial().equals(RegionalRouteContract.tileState(.5, first)) &&
                                    terminal.position().equals(expected.position()) &&
                                    terminal.velocity().x() == 0 && terminal.velocity().y() == 0 &&
                                    terminal.velocity().z() == 0 && terminal.support().equals(expected.support()) &&
                                    terminal.hostState() == expected.hostState() &&
                                    geometryCalls.get() == calls,
                                "geometry callbacks end at acquisition; placement uses the common frame "
                                    + first + " -> " + last + ": " + sequence.initial() + " -> "
                                    + sequence.terminal() + ", callbacks " + calls + " -> " + geometryCalls.get());
                        admit(plan);
                    }
                }
            }
        }
    }
    private static NativeRegionalWorld.RouteBuild
    fromRegionalStop(Fixture f, NativeRegionalRouteQuery route, NavigationProfile profile,
                     Departure departure, DetailKind kind, AtomicInteger loads) {
        var input = physicalWindow(f, profile, new Revision(1902, 1), BYTES);
        if (kind == DetailKind.DECLARED) {
            return f.world.refinePhysical(route, 0, input, (revision, bytes, work) -> {
                loads.incrementAndGet();
                return stationaryDeclaredRegion(revision);
            }, null, departure);
        }
        return f.world.refinePhysical(route, 0, input, null, (revision, bytes, work) -> {
            loads.incrementAndGet();
            return RegionalRouteContract.nativeRegion(revision, kind);
        }, departure);
    }

    private static RegionalRefinement.Load stationaryDeclaredRegion(Revision revision) {
        return declaredRegion(revision, true, true, new AtomicInteger(),
            x -> new State(new Vec3(x, 0, 0), new Vec3(0, 0, 0), OptionalLong.empty(), 8));
    }

    private static NativeRegionalRouteQuery restartGuide(Revision topology, long goal) {
        var limits = new RegionalRoute.Limits(WORK, 32, 64, BYTES, 2, 128, BYTES);
        var input = new RegionalRoute.Input(topology, 0, goal, BODY, SearchStrategy.A_STAR, true, limits);
        var route = NativeRegionalRouteQuery
            .open(input, new RegionalRouteContract.Host(false, false, 0, goal)).query().orElseThrow();
        if (route.advance(32).search().status() != SearchQuery.Phase.FOUND) {
            route.close();
            throw new AssertionError("regional restart guide must be ready");
        }
        return route;
    }

    private static void regionalStopRestart() {
        for (var kind : List.of(DetailKind.DECLARED, DetailKind.VOLUME)) {
            boolean geometry = kind == DetailKind.VOLUME;
            var loads = new AtomicInteger();
            var topology = new Revision(TOPOLOGY.identity(), TOPOLOGY.revision() + 1);
            try (var f = new Fixture();
                 var physical = BoundProfile.adopt(f.profile.share(BYTES).profile().orElseThrow());
                 var original = restartGuide(TOPOLOGY, 1); var route = restartGuide(topology, 1);
                 var wrong = restartGuide(topology, 2)) {
                var firstWindow = physicalWindow(f, physical, new Revision(2000, 1), BYTES);
                var first = f.world.refinePhysical(
                    original, 0, firstWindow,
                    geometry ? null : (revision, bytes, work)
                        -> stationaryDeclaredRegion(revision),
                    geometry ? (revision, bytes, work)
                                   -> RegionalRouteContract.nativeRegion(revision, kind)
                             : null,
                    null);
                var preparation = first.preparation().orElseThrow();
                try (var previous = preparation.plan().orElseThrow()) {
                    ready(previous);
                    var initial = previous.sequence().orElseThrow().initial();
                    admit(previous);
                    var driver = new ExecutionDriver(BODY, WORLD, initial);
                    JniExecutionContract.begin(previous, driver);
                    if (geometry)
                        settle(previous, driver, JniExecutionContract.command(previous.propose(driver.current, .25)));
                    previous.requestInterruption();
                    var interruption = JniExecutionContract.command(previous.propose(driver.current, .25));
                    var pending = fromRegionalStop(f, route, physical,
                                                   new Departure(BoundExecution.view(previous),
                                                                 driver.current, Optional.empty()),
                                                   kind, loads);
                    require(pending.lookupStatus() == Status.AUTHORITY_UNRESOLVED && loads.get() == 0 &&
                                pending.lookupWork() == 0,
                            "pending interrupt invokes neither the guide nor the provider");
                    settle(previous, driver, interruption);
                    var previousView = BoundExecution.view(previous);
                    var stopped = previous.regionalStop().orElseThrow().observation();
                    require(stopped.equals(driver.current) && previous.regionalResidentBytes() == 0,
                            "actual applied stop retires the old window");
                    var departure = new Departure(previousView, stopped, Optional.empty());
                    var redirected = fromRegionalStop(f, wrong, physical, departure, kind, loads);
                    require(redirected.lookupStatus() == Status.INVALID && loads.get() == 0,
                            "a stop to one abstract goal cannot authorize changing destination");

                    if (geometry) {
                        require(!stopped.state().equals(initial), "use a real off-anchor stop");
                        var unconnected =
                            fromRegionalStop(f, route, physical, departure, kind, loads);
                        require(unconnected.preparation().orElseThrow().report().status() == Status.UNSUPPORTED,
                                "the stop state is never snapped to the anchor " + unconnected);
                        loads.set(0);
                        driver.revise();
                        f.host.revision = driver.current.source();
                        var stale = fromRegionalStop(
                            f, route, physical,
                            new Departure(previousView, driver.current, Optional.empty()), kind,
                            loads);
                        require(stale.preparation().orElseThrow().report().status() == Status.STALE &&
                                    loads.get() == 0,
                                "a world edit requires a connector before the region can load");
                    }
                    var model = new Revision(2001, 1);
                    var connection = geometry ? Optional.of(new CubicMovement(model, 20, 100, 100, 10,
                        0, 1, 2, 1, 3, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                        EndpointSupport.FORBIDDEN)) : Optional.<CubicMovement>empty();
                    var resumed = fromRegionalStop(
                        f, route, physical, new Departure(previousView, driver.current, connection),
                        kind, loads);
                    var build = resumed.preparation().orElseThrow();
                    try (var next = build.plan().orElseThrow(
                             () -> new AssertionError("restart " + kind + " from " + stopped + ": " + build.report()))) {
                        route.close();
                        previous.close();
                        ready(next);
                        require(next.sequence().orElseThrow().initial().equals(driver.current.state()) &&
                                    (!geometry || next.phase(0).orElseThrow().candidate().phase().model().equals(model)),
                                "native sequence retains the stopped observation and the validated connector");
                        var admitted = next.admit(new Revision(EXECUTION.identity() + 1, 1));
                        require(admitted.committed(), "new execution borrows the observation, not the authority");
                        JniExecutionContract.begin(next, driver);
                        JniExecutionContract.stop(next, driver);
                        require(next.regionalStop().orElseThrow().destination() == 1,
                                "the next observed stop still retains the original destination");
                    }
                }
            }
        }
    }
    private static void composition() {
        guideComposition();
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
                Optional.of(new RegionalPort(2, 0, model, 2, Optional.empty())), BODY,
                new Revision(399, 1));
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
        guideContracts();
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
    /** Same real incoming plan, borrowed by a local-phase owner without a regional frontier. */
    static void rejectNonregionalStage(NativeExecution.Owner owner) {
        try (var fixture = new Fixture(); var successor = fixture.passage(1)) {
            ready(successor);
            var before = owner.execution();
            require(
                owner.stageRegional(successor, new Revision(899, 1), BYTES) !=
                        MovementStatus.READY &&
                    successor.sequence().isPresent() && owner.execution().equals(before),
                "local phase refuses staging through the actual kernel, leaving both owners intact");
        }
    }
    static void rejectSessionStage(NativeExecution.Owner owner) {
        try (var fixture = new Fixture(); var successor = fixture.passage(1)) {
            ready(successor);
            try {
                owner.stageRegional(successor, new Revision(899, 1), BYTES);
                throw new AssertionError("Session cannot acquire a regional window");
            } catch (ExecutionException failure) {
                require(failure.status() == Status.INVALID && successor.sequence().isPresent(),
                        "session role rejection leaves the real incoming window unconsumed");
            }
        }
    }
    static void requireRetainedWorld(NativeRegionalWorld world) {
        long resident = world.residentBytes();
        try {
            world.close();
            throw new AssertionError("Closed a world with a live dependent");
        } catch (PlanningException failure) {
            require(failure.report().status() == Status.AUTHORITY_UNRESOLVED &&
                        world.residentBytes() == resident,
                    "refused closure preserves the regional world and its budget");
        }
    }
    private static void ownership() throws Exception {
        guideOwnership();
        try (var fixture = new Fixture(BYTES, true)) {
            try (var plan = fixture.open(0)) {
                requireRetainedWorld(fixture.world);
                ready(plan);
                admit(plan);
                JniExecutionContract.finish(plan, driver());
            }
            require(fixture.world.residentBytes() == 0, "retiring a plan releases the world budget");
            fixture.world.close();
            fixture.world.close();
            expect(IllegalStateException.class, fixture.world::residentBytes);
        }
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
        guideResources();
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
            var spentCaps = new NativeRegionalWorld.Limits(
                new NativePlan.Limits(1, BYTES, BYTES, 1), BYTES, provider, BYTES);
            var spent = fixture.open(0, spentCaps);
            require(spent.plan().isEmpty() && spent.report().status() == Status.WORK_LIMIT &&
                        spent.report().work() == 1 && fixture.loads == 0,
                    "regional preparation keeps the credit already consumed");
            var smallProvider = fixture.open(0, limits(WORK, BYTES, provider - 1, BYTES));
            require(smallProvider.plan().isEmpty() &&
                        smallProvider.report().status() == Status.MEMORY_LIMIT &&
                        smallProvider.report().work() == 0 && fixture.loads == 0,
                    "provider control refusal precedes loading and work");
            for (var bounded :
                 List.of(limits(0, BYTES, provider, BYTES), limits(WORK, 0, provider, BYTES),
                         limits(WORK, BYTES, provider, 0))) {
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
        guideConsumers();
        liveRouteConsumers();
        declaredProvider();
        geometryProvider();
        regionalStopRestart();
        JniRegionalRepairContract.run();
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
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI regional plan " + category + " passed");
    }
}
