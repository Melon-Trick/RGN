// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.DoubleFunction;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.search.FactoryValues.Selection;
import rgn.internal.jni.navigation.search.BoundRegistry;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.HostMovementModel;
import rgn.geometry.Bounds;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.profile.ProfileComposition;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairSelection;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.source.MovementSource;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.support.QueryContext;

/** Actual host topology/catalogue -> native context/search -> prepared physical sequence. */
public final class JniMovementSourceContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42,
                              MID = Long.MIN_VALUE + 15, GOAL = -1, ACTION = Long.MIN_VALUE + 71;
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Revision WORLD = new Revision(7, 2), GOOD = new Revision(4, 1);
    private static final NativeContext.Limits CAPTURE =
        new NativeContext.Limits(16, 16, 16, BYTES, BYTES, WORK, BYTES);
    private static final NativeContext.SourceLimits SOURCE =
        new NativeContext.SourceLimits(BYTES, BYTES, BYTES);
    private static final NativePlan.Limits PLAN = new NativePlan.Limits(WORK, BYTES, BYTES);
    private static final NativeProfile.Policy POLICY = new NativeProfile.Policy(
        true, true, true, true, true, true, true, true, true, true, true, true);
    private static void require(boolean value, String detail) {
        if (!value)
            throw new AssertionError(detail);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    static State state(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    static class Host implements MovementSource {
        DoubleFunction<State> stateAt = JniMovementSourceContract::state;
        long version = 1, revisions, states, expands, describes, exhaustions, model = 1;
        long body = BODY;
        boolean empty, missing, nonfinite, wrongFrom, repeat, overdraw, allocate, oversized,
            polluted, drift, accepted;
        RuntimeException metadataError, stateError, expansionError, descriptionError;
        Availability completion = Availability.READY;
        Context borrowed;
        Sink sink;
        MemorySegment memory;
        Runnable nested;
        @Override
        public Revision revision() {
            revisions++;
            if (metadataError != null)
                throw metadataError;
            return new Revision(22, version);
        }
        private void context(Context input) {
            borrowed = input;
            input.consume(1);
            if (overdraw)
                input.consume(input.remainingWork() + 1);
            if (allocate || oversized) {
                memory = input.allocate(oversized ? BYTES * 2 : 32, 8);
                memory.set(ValueLayout.JAVA_LONG, 0, BODY);
            }
        }
        @Override
        public Node state(long id, Context input) {
            states++;
            context(input);
            if (stateError != null)
                throw stateError;
            if (polluted)
                return polluted();
            var value = stateAt.apply(id == 0 ? 0 : id == MID ? 1 : 2);
            if (nonfinite)
                value = new State(new Vec3(Double.NaN, 0, 0), VELOCITY, OptionalLong.empty(), 8);
            return new Node(Availability.READY, missing || (id != 0 && id != MID && id != GOAL)
                                                    ? Optional.empty()
                                                    : Optional.of(value));
        }
        @SuppressWarnings({"rawtypes", "unchecked"})
        private Node polluted() {
            return new Node(Availability.READY, (Optional)Optional.of("not a State"));
        }
        Transition transition(long from) {
            boolean first = from == 0;
            return new Transition(
                wrongFrom ? 123 : from, first ? MID : GOAL, first ? ACTION : 0, model,
                new MovementModel.Request(stateAt.apply(first ? 0 : 1),
                                          stateAt.apply(first ? 1 : 2), body, 1));
        }
        @Override
        public Availability expand(long id, Sink output, Context input) {
            expands++;
            context(input);
            sink = output;
            if (expansionError != null)
                throw expansionError;
            if (nested != null)
                nested.run();
            if (drift)
                version++;
            if (!empty && id != GOAL) {
                accepted = output.offer(transition(id));
                if (repeat)
                    for (int i = 0; i < 20; ++i)
                        output.offer(transition(id));
            }
            return Availability.READY;
        }
        @Override
        public Lookup describe(long action, Context input) {
            describes++;
            context(input);
            if (descriptionError != null)
                throw descriptionError;
            return new Lookup(Availability.READY, action == ACTION ? Optional.of(transition(0))
                                                  : action == 0    ? Optional.of(transition(MID))
                                                                   : Optional.empty());
        }
        @Override
        public Availability exhaustion() {
            return completion;
        }
    }
    static class World implements MovementWorld {
        int validates;
        boolean collision, reemit, parentAccess;
        Host source;
        RuntimeException error;
        @Override
        public Metadata metadata() {
            return new Metadata(WORLD, ZERO);
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
            validates++;
            if (error != null)
                throw error;
            require(candidate.body() == BODY && trajectory.body() == BODY &&
                        trajectory.model().equals(GOOD),
                    "actual body and sorted catalogue model");
            require(trajectory.sample(.5).status() == Status.READY &&
                        trajectory.bounds(0, 1).status() == Status.READY,
                    "real nested trajectory sampling/interval bounds");
            if (source != null && source.sink != null) {
                if (parentAccess)
                    expect(IllegalStateException.class, () -> source.borrowed.remainingWork());
                if (reemit) {
                    reemit = false;
                    expect(IllegalStateException.class,
                           () -> source.sink.offer(source.transition(0)));
                }
            }
            return new Check(collision ? MovementStatus.REFUSED : MovementStatus.READY,
                             collision ? MovementRefusal.COLLISION : MovementRefusal.NONE,
                             MovementCoverage.WHOLE_MOVEMENT, WORLD);
        }
    }
    private static NativeCatalogue catalogue() {
        var description = JniModelOwnersContract.description(false);
        var entries = List.of(
            new MovementCatalogue.Entry("z.good", new MovementCatalogue.Declared(GOOD, description),
                                        new MovementCatalogue.Generation(.1, List.of(.25))),
            new MovementCatalogue.Entry(
                "a.other", new MovementCatalogue.Declared(new Revision(3, 1), description),
                new MovementCatalogue.Generation(.1, List.of(.25))));
        return NativeCatalogue
            .create(new Revision(90, 1), entries,
                    new NativeCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
            .catalogue()
            .orElseThrow();
    }
    static NativeProfile profile(String strategy) { return profile(strategy, Optional.empty()); }
    static NativeProfile repairProfile(String strategy) {
        return profile("rgn.astar",
                       Optional.of(new RepairSelection(strategy, BYTES, 64, new Revision(14, 1))));
    }
    private static NativeProfile profile(String strategy, Optional<RepairSelection> repair) {
        return profile(strategy, repair, Optional.empty());
    }
    static NativeProfile smoothingProfile(List<String> chain, boolean repair) {
        var smoothing = new SmoothingSelection(
            new PlanSmoothing.Parameters(
                new PlanSmoothing.Limits(8, BYTES, 32, 16, 16, 16, BYTES, BYTES),
                Optional.of(new PlanSmoothing.Gradient(1, .1, 1, 1e-6, 16)),
                Optional.of(new PlanSmoothing.Natural(1, 1e-6))),
            chain.stream().map(AlgorithmKey::of).toList());
        return profile(
            "rgn.astar",
            repair ? Optional.of(new RepairSelection("rgn.lpastar", BYTES, 64, new Revision(14, 1)))
                   : Optional.empty(),
            Optional.of(smoothing));
    }
    private static NativeProfile profile(String strategy, Optional<RepairSelection> repair,
                                         Optional<SmoothingSelection> smoothing) {
        var settings = new NativeProfile.Settings(
            strategy, new NavigationRequest.Search(64, 128, BYTES), new Checks(BYTES, 1e-6, 1e-6),
            new Sequence(16, BYTES, BYTES),
            new Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.empty()), BYTES, Optional.empty(),
            Optional.empty(), smoothing, Optional.empty(), Optional.empty(), Optional.empty(),
            NativeProfile.Domains.GROUND_AND_VOLUME);
        return profile(settings, repair, new Revision(12, 1));
    }

    static NativeProfile flightProfile() {
        var settings = new NativeProfile.Settings(
            "rgn.astar", new NavigationRequest.Search(128, 128, 8 * BYTES),
            new Checks(BYTES, 1e-7, 1e-7), new Sequence(128, 4 * BYTES, BYTES),
            new Execution(1e-6, 1e-6, 1e-6, .125, 65536, Optional.empty()), BYTES, Optional.empty(),
            Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
            NativeProfile.Domains.GROUND_AND_VOLUME);
        var repair = new RepairSelection("rgn.lpastar", BYTES, 128, new Revision(14, 1));
        return profile(settings, Optional.of(repair), new Revision(61, 1));
    }

    private static NativeProfile profile(NativeProfile.Settings settings, Optional<RepairSelection> repair,
                                         Revision effective) {
        var input = new NativeProfile.Input(settings, NativeProfile.Overrides.none(),
                                            new ProfileComposition.Revisions(new Revision(10, 1),
                                                                             new Revision(11, 1),
                                                                             effective),
                                            Optional.empty(), Optional.empty(), POLICY,
                                            Optional.of(POLICY), repair, Optional.empty());
        var result = NativeProfile.create(
            input, new NativeProfile.SetupLimits(
                       WORK, BYTES, new NativeProfile.ConversionLimits(BYTES, 4096, 16, 16),
                       new ProfileComposition.CaptureLimits(4096, 16, 16, 16, 16, BYTES),
                       new ProfileComposition.StagingLimits(4096, 16, BYTES, 16),
                       new NativeProfile.ResolutionLimits(4096, 16, 4096, 16, BYTES, 16, BYTES)));
        require(result.report().status() == Status.READY, "source profile " + result.report());
        return result.profile().orElseThrow();
    }
    private static NativeContext.Build capture(Host source, NativeContext.SourceLimits controls,
                                               NativeContext.Limits limits) {
        try (var models = catalogue();
             var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow()) {
            return NativeContext.source(
                new NativeContext.SourceSetup(source, models, 0, GOAL, controls), registries,
                limits);
        }
    }
    static NativeContext context(Host source) {
        var result = capture(source, SOURCE, CAPTURE);
        require(result.report().status() == Status.READY, "context " + result.report());
        return result.context().orElseThrow();
    }
    static NativeContext context(Host source, NativeRegistries registries) {
        try (var models = catalogue()) {
            return NativeContext
                .source(new NativeContext.SourceSetup(source, models, 0, GOAL, SOURCE), registries,
                        CAPTURE)
                .context()
                .orElseThrow();
        }
    }
    static NativeContext.Build capture(Host source, Selection registries,
                                       NativeContext.Limits limits) {
        try (var models = catalogue()) {
            return NativeContext.source(
                new NativeContext.SourceSetup(source, models, 0, GOAL, SOURCE), registries, limits);
        }
    }
    static NativeContext context(Host source, Selection registries) {
        return capture(source, registries, CAPTURE).context().orElseThrow();
    }
    static NativePlan.Build open(NativeContext context, NativeProfile profile, World world,
                                 NativePlan.Limits limits) {
        try (var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            request.usingProfile(profile).in(world).from(state(0)).goal(state(2));
            return request.open(new Revision(17, 1), limits);
        }
    }
    private static NativePlan ready(NativePlan.Build build) {
        require(build.report().status() == Status.READY, "open " + build.report());
        return build.plan().orElseThrow();
    }
    private static NativePlan.Report outcome(NativePlan.Build build) {
        if (build.plan().isEmpty())
            return build.report();
        try (var plan = build.plan().orElseThrow()) {
            return plan.advance(1000);
        }
    }
    private static void composition() {
        for (var strategy : List.of("rgn.astar", "rgn.dijkstra")) {
            var source = new Host();
            var world = new World();
            try (var context = context(source); var profile = profile(strategy)) {
                require(source.states == 0 && source.revisions == 0,
                        "capture never executes topology");
                try (var plan = ready(open(context, profile, world, PLAN))) {
                    require(plan.advance(1000).snapshot().orElseThrow().phase() ==
                                NativePlan.Phase.READY,
                            "real source route");
                    var sequence = plan.sequence().orElseThrow();
                    require(sequence.phases() == 2 && sequence.initial().equals(state(0)) &&
                                sequence.terminal().equals(state(2)) && sequence.body() == BODY &&
                                sequence.cost() == 6 && source.expands > 0 &&
                                source.describes > 0 && world.validates > 0,
                            "physical sequence and native objective");
                    require(plan.phase(0).orElseThrow().candidate().phase().model().equals(GOOD),
                            "catalogue sorted index, captured after catalogue facade closure");
                }
            }
        }
    }
    private static void contracts() {
        for (int kind = 0; kind < 6; ++kind) {
            var source = new Host();
            if (kind == 0)
                source.model = 2;
            if (kind == 1)
                source.model = -1;
            if (kind == 2)
                source.nonfinite = true;
            if (kind == 3)
                source.missing = true;
            if (kind == 4)
                source.wrongFrom = true;
            if (kind == 5)
                source.polluted = true;
            try (var context = context(source); var profile = profile("rgn.astar")) {
                var result = outcome(open(context, profile, new World(), PLAN));
                require(result.status() != Status.READY,
                        "invalid source input " + kind + ": " + result);
                if (kind == 5)
                    require(result.failure().orElseThrow() instanceof ClassCastException,
                            "erased node state type checked");
            }
        }
        var source = new Host();
        try (var context = context(source);
             var selected = JniContextContract.profile("rgn.astar")) {
            var result = outcome(open(context, selected, new World(), PLAN));
            require(result.status() == Status.UNSUPPORTED && source.states == 0 &&
                        source.revisions == 0,
                    "source-managed movements cannot be reconfigured by selected profile");
        }
    }
    private static void ownership() throws Exception {
        try (var registry =
                 BoundSearchRegistry.create(new SearchRegistry.Limits(0, 0, WORK, BYTES, BYTES, 0))
                     .registry()
                     .orElseThrow();
             var models = catalogue()) {
            var root = ((BoundRegistry)registry).nativeValue();
            require(!root.inspect().captured(), "root's own aliases are not external captures");
            try (var original =
                     NativeContext
                         .source(new NativeContext.SourceSetup(new Host(), models, 0, GOAL, SOURCE),
                                 root, CAPTURE)
                         .context()
                         .orElseThrow();
                 var alias = original.share(BYTES).context().orElseThrow()) {
                original.close();
                require(root.inspect().captured(),
                        "context alias retains the actual registry snapshot");
                try {
                    registry.close();
                    throw new AssertionError(
                        "public registry closed before captured context alias");
                } catch (SearchException refused) {
                    require(refused.status() == Status.AUTHORITY_UNRESOLVED,
                            "public close retains its native owner");
                }
            }
            require(!root.inspect().captured(),
                    "last context retirement releases its native captures");
        }
        var source = new Host();
        source.allocate = true;
        var original = context(source);
        var copied = original.share(BYTES).context().orElseThrow();
        original.close();
        var profile = profile("rgn.astar");
        var plan = ready(open(copied, profile, new World(), PLAN));
        copied.close();
        profile.close();
        try (plan) {
            require(plan.advance(1000).snapshot().orElseThrow().phase() == NativePlan.Phase.READY,
                    "context/profile/catalogue facades closed before plan completion");
            expect(IllegalStateException.class, () -> source.borrowed.remainingWork());
            expect(IllegalStateException.class, () -> source.memory.get(ValueLayout.JAVA_LONG, 0));
            expect(IllegalStateException.class, () -> source.sink.offer(source.transition(0)));
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    plan.report();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof WrongThreadException, "foreign plan owner refused");
        }
        var thrown = new AtomicReference<Throwable>();
        var virtual = Thread.ofVirtual().start(() -> {
            try (var context = context(new Host()); var config = profile("rgn.astar")) {
                Thread.sleep(1);
                require(outcome(open(context, config, new World(), PLAN)).status() == Status.READY,
                        "virtual owner and callbacks after suspension");
            } catch (Throwable error) {
                thrown.set(error);
            }
        });
        virtual.join();
        require(thrown.get() == null, "virtual failure " + thrown.get());
    }
    private static void resources() {
        var source = new Host();
        var controls = NativeContext.sourceControls();
        var built = capture(source, SOURCE, CAPTURE);
        var facts = built.report();
        built.context().orElseThrow().close();
        var exact = new NativeContext.Limits(0, 0, 0, facts.statistics().peakBytes(), 0,
                                             facts.work(), facts.handleBytes());
        long logical = Math.max(
            controls.lookupBytes(),
            Math.max(controls.nodeBytes(), controls.statusBytes() + controls.transitionBytes()));
        try (var context =
                 capture(source,
                         new NativeContext.SourceLimits(controls.controlBytes(), 0, logical), exact)
                     .context()
                     .orElseThrow();
             var profile = profile("rgn.astar")) {
            long work, peak, peer;
            var baseline = open(context, profile, new World(), PLAN);
            try (var plan = ready(baseline)) {
                var finished = plan.advance(1000);
                require(finished.status() == Status.READY,
                        "exact source controls and logical bytes");
                work = finished.work();
                peak = finished.peakBytes();
                peer = finished.handleBytes();
            }
            require(outcome(open(context, profile, new World(),
                                 new NativePlan.Limits(work, peak, peer)))
                            .status() == Status.READY,
                    "exact plan work/PMR/peer");
            require(outcome(open(context, profile, new World(),
                                 new NativePlan.Limits(work - 1, BYTES, BYTES)))
                            .status() == Status.WORK_LIMIT,
                    "reduced plan work, no implicit retry");
        }
        long previousRevisions = source.revisions;
        require(capture(source,
                        new NativeContext.SourceLimits(controls.controlBytes() - 1, BYTES, BYTES),
                        CAPTURE)
                            .report()
                            .status() == Status.MEMORY_LIMIT &&
                    source.revisions == previousRevisions,
                "control preflight");
        for (int kind = 0; kind < 3; ++kind) {
            var limited = new Host();
            if (kind == 0)
                limited.overdraw = true;
            if (kind == 1)
                limited.oversized = true;
            var caps = kind == 2 ? new NativeContext.SourceLimits(
                                       BYTES, BYTES,
                                       controls.statusBytes() + controls.transitionBytes() - 1)
                                 : SOURCE;
            try (var context = capture(limited, caps, CAPTURE).context().orElseThrow();
                 var profile = profile("rgn.astar")) {
                limited.repeat = kind == 2;
                var result = outcome(open(context, profile, new World(), PLAN));
                require(result.status() == (kind == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                            result.failure().isEmpty(),
                        "source work/scratch/logical refusal " + result);
            }
        }
    }
    private static void consumers() {
        hostedConsumer();
        var source = new Host();
        var world = new World();
        world.source = source;
        world.parentAccess = true;
        try (var context = context(source); var profile = profile("rgn.astar")) {
            require(outcome(open(context, profile, world, PLAN)).status() == Status.READY,
                    "downstream physics suspends then restores parent token");
            world.reemit = true;
            require(outcome(open(context, profile, world, PLAN)).status() != Status.READY &&
                        !source.accepted,
                    "swallowed downstream reemission remains latched invalid and stops emitter");
            world.parentAccess = false;
            world.error = new IllegalArgumentException("ordinary world callback failure");
            require(outcome(open(context, profile, world, PLAN)).failure().orElseThrow() ==
                        world.error,
                    "downstream world original cause");
            world.error = null;
            require(outcome(open(context, profile, world, PLAN)).status() == Status.READY,
                    "world failure does not permanently poison source metadata");
            world.collision = true;
            require(outcome(open(context, profile, world, PLAN)).status() == Status.NO_PATH,
                    "physical collision excludes transitions");
        }
        for (int kind = 0; kind < 4; ++kind) {
            var host = new Host();
            var cause = new IllegalArgumentException("original source fault " + kind);
            try (var context = context(host); var profile = profile("rgn.astar")) {
                if (kind == 0)
                    host.metadataError = cause;
                if (kind == 1)
                    host.stateError = cause;
                if (kind == 2)
                    host.expansionError = cause;
                if (kind == 3)
                    host.descriptionError = cause;
                var result = outcome(open(context, profile, new World(), PLAN));
                require(result.status() == Status.CALLBACK_FAILURE &&
                            result.failure().orElseThrow() == cause,
                        "first source cause identity");
                if (kind == 0) {
                    long revisions = host.revisions;
                    host.metadataError = null;
                    var again = outcome(open(context, profile, new World(), PLAN));
                    require(again.failure().orElseThrow() == cause && host.revisions == revisions,
                            "fatal metadata cause retained once, never retried");
                } else {
                    host.stateError = null;
                    host.expansionError = null;
                    host.descriptionError = null;
                    var recovered = outcome(open(context, profile, new World(), PLAN));
                    require(recovered.status() == Status.READY,
                            "ordinary callback failure must not poison source metadata: " +
                                recovered);
                }
            }
        }
        for (var completion :
             List.of(Availability.MISSING_DATA, Availability.UNSUPPORTED, Availability.READY)) {
            var host = new Host();
            host.empty = true;
            host.completion = completion;
            try (var context = context(host); var profile = profile("rgn.astar")) {
                var result = outcome(open(context, profile, new World(), PLAN));
                require(result.status() == (completion == Availability.READY ? Status.NO_PATH
                                            : completion == Availability.MISSING_DATA
                                                ? Status.MISSING_DATA
                                                : Status.UNSUPPORTED),
                        "honest exhaustion " + result);
            }
        }
        var incomplete = new Host();
        incomplete.completion = Availability.MISSING_DATA;
        try (var context = context(incomplete); var profile = profile("rgn.astar")) {
            require(outcome(open(context, profile, new World(), PLAN)).status() == Status.READY &&
                        incomplete.exhaustions == 0,
                    "known route succeeds without a global completeness claim");
        }
        var invalidMetadata = new Host();
        invalidMetadata.version = 0;
        try (var context = context(invalidMetadata); var profile = profile("rgn.astar")) {
            var firstInvalid = outcome(open(context, profile, new World(), PLAN));
            require(firstInvalid.status() == Status.INVALID,
                    "zero metadata revision cannot form a coherent attempt: " + firstInvalid);
            long calls = invalidMetadata.revisions;
            invalidMetadata.version = 1;
            require(outcome(open(context, profile, new World(), PLAN)).status() == Status.INVALID &&
                        invalidMetadata.revisions == calls,
                    "invalid snapshot stays invalid without implicit metadata retry");
        }
        var stale = new Host();
        stale.drift = true;
        try (var context = context(stale); var profile = profile("rgn.astar")) {
            require(outcome(open(context, profile, new World(), PLAN)).status() == Status.STALE,
                    "topology revision change refuses the attempt");
        }
    }
    private static void hostedConsumer() {
        var producer = new JniModelOwnersContract.Host() {
            @Override
            public HostMovementModel.Result<MovementModel.Sample> sample(
                MovementModel.Candidate candidate, double elapsed, QueryContext context) {
                samples++;
                if (error != null)
                    throw error;
                return new HostMovementModel.Result<>(
                    Status.READY,
                    new MovementModel.Sample(
                        state(candidate.phase().initial().position().x() + elapsed), ZERO, false));
            }
            @Override
            public HostMovementModel.Result<Bounds> bounds(
                MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
                double initial = candidate.phase().initial().position().x();
                return new HostMovementModel.Result<>(
                    Status.READY,
                    new Bounds(new Vec3(initial + begin, 0, 0), new Vec3(initial + end, 0, 0)));
            }
        };
        var source = new Host();
        source.model = 0;
        try (var model = NativeModel.hosted(GOOD, false, BYTES, producer,
                                            HostMovementModel.Capabilities.NONE);
             var models =
                 NativeCatalogue
                     .create(new Revision(90, 1),
                             List.of(new MovementCatalogue.Entry(
                                 "opaque", new MovementCatalogue.Hosted(GOOD, model),
                                 new MovementCatalogue.Generation(.1, List.of(.25)))),
                             new NativeCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow();
             var context =
                 NativeContext
                     .source(new NativeContext.SourceSetup(source, models, 0, GOAL, SOURCE),
                             registries, CAPTURE)
                     .context()
                     .orElseThrow();
             var profile = profile("rgn.astar")) {
            models.close();
            model.close();
            require(outcome(open(context, profile, new World(), PLAN)).status() == Status.READY &&
                        producer.samples > 0,
                    "actual hosted model survives facade retirement through source");
            producer.error =
                new IllegalArgumentException("host model failure inside source emission");
            require(outcome(open(context, profile, new World(), PLAN)).failure().orElseThrow() ==
                        producer.error,
                    "source preserves original downstream hosted-model cause");
            producer.error = null;
            require(outcome(open(context, profile, new World(), PLAN)).status() == Status.READY,
                    "hosted-model failure does not poison source metadata");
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
        default -> throw new IllegalArgumentException("Unknown movement source category");
        }
        System.out.println("JNI movement source " + args[1] + ": passed");
    }
}
