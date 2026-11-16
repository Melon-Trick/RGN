// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Function;
import java.util.function.Supplier;
import rgn.coordination.GroupStart.Member;
import rgn.coordination.GroupStart;
import rgn.coordination.GroupStop;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceTrace;
import rgn.motion.avoidance.SeparationProof.Limits;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof.ProofLimits;
import rgn.motion.avoidance.SeparationProof.Report;
import rgn.motion.avoidance.SeparationProof;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.ExecutionDriver.expectRetained;
import static rgn.ExecutionDriver.references;

public final class GroupContract {
    private static final Revision WORLD = new Revision(1, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final double STEP = .125;
    private static final double ERROR = 1e-6;
    private static final double BRAKE = .25, STOP_DURATION = .5;
    private static final Metadata SNAPSHOT = new Metadata(WORLD, new Revision(2, 1),
        new Revision(3, 1), new Bounds(new Vec3(-32, -32, -32), new Vec3(32, 32, 32)), 0, 0);
    private static final Separation SEPARATION = new Separation(2, 4, 1, .125);
    private static final Limits LIMITS = limits(65536, 1 << 18);
    private static final Limits COMPARISON_LIMITS = new Limits(65536, 1 << 18, 66, 2, 2, 3, 12);
    private static final ProofLimits PROOF_LIMITS = new ProofLimits(65536, 1 << 18, 2, 3, 12);
    private static final AvoidanceSnapshot.Projection PROJECTION =
        new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0);

    private GroupContract() {}

    private enum Scenario { ARRIVAL, CROSSING, BRAKING, HOLDING, WORLD_CHANGED }

    public static void main(String[] args) throws Exception {
        var category = args[args.length - 1];
        if (category.startsWith("independent-trace")) {
            if (args.length == 3)
                BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
            NativeLibrary.load(Path.of(args[0]));
            switch (category) {
            case "independent-trace" -> externalTrace();
            case "independent-trace-resources" -> traceResources();
            case "independent-trace-ownership" -> traceOwnership();
            default -> throw new IllegalArgumentException(category);
            }
            System.out.println("PASS " + category);
            return;
        }
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = MovementPreparation.load(Path.of(args[0]));
        foreignSnapshot();
        for (var scenario :
            List.of(Scenario.ARRIVAL, Scenario.CROSSING, Scenario.BRAKING, Scenario.HOLDING)) {
            journey(planner, null, scenario);
        }
        var volume = VolumePlanner.load(Path.of(args[0]));
        for (var scenario : List.of(Scenario.ARRIVAL, Scenario.BRAKING, Scenario.WORLD_CHANGED)) {
            journey(planner, volume, scenario);
        }
        externalTrace();
        System.out.println(
            "group Java: continuous proof, independent actors, arrivals, braking, holds, receipts and quotas");
        System.out.println(
            "group Java: mixed Ground Plan and Volume Session, live world and exact receipts");
    }

    private static void foreignSnapshot() {
        AvoidanceSnapshot foreign = () -> {};
        try {
            GroupStart.verify(foreign, epoch(SNAPSHOT), List.of(), PROOF_LIMITS);
            throw new AssertionError("foreign snapshot accepted");
        } catch (IllegalArgumentException expected) {
            require(expected.getMessage().contains("RGN-built avoidance snapshot"),
                "foreign snapshot refused before native proof");
        }
    }

    private static MovementSequenceRequest request(
        long body, double start, double goal, double lane) {
        var initial = supported(start, lane);
        var terminal = supported(goal, lane);
        var move = new CubicMovement(new Revision(5, 1), 10, 20, 10, 2, 0, 2, 1, 0, 0,
            MovementMetric.SPATIAL, Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED);
        return new MovementSequenceRequest(WORLD, new Revision(4, body), body, new Vec3(0, -10, 0),
            initial, terminal, List.of(move),
            List.of(new MovementSequenceRequest.Phase(0, terminal, 2)),
            new PreparationSettings(ERROR, ERROR, ERROR, STEP),
            new PreparationLimits(65536, 4096, 1, 1, 4096, 4096, 4096, 4096));
    }

    private static State supported(double x, double lane) {
        return new State(new Vec3(x, 0, lane), ZERO, OptionalLong.of(1), 0);
    }

    private static Observation observe(long body, State state) {
        return new Observation(body, WORLD, 1, 0, state, Optional.empty());
    }

    private static Actor actor(Observation observed, boolean velocity) {
        var p = observed.state().position();
        var half = .125;
        return new Actor(observed,
            new Bounds(new Vec3(p.x() - half, p.y() - half, p.z() - half),
                new Vec3(p.x() + half, p.y() + half, p.z() + half)),
            velocity);
    }

    private static Limits limits(long work, long bytes) {
        return new Limits(work, bytes, 3, 2, 2, 3, 12);
    }

    private static void verify(
        List<Actor> actors, List<Member> members, Limits limits, Status expected) {
        var result = GroupStart.verify(SNAPSHOT, actors, members, SEPARATION, limits);
        require(result.status() == expected && result.work() <= limits.work()
                && result.peakBytes() <= limits.maximumBytes(),
            "expected group proof " + expected + " got " + result);
    }

    private static ProofEpoch epoch(Metadata snapshot) {
        return new ProofEpoch(snapshot.world(), snapshot.population(), snapshot.frame());
    }

    private static AvoidanceSnapshot.Build buildShared(Metadata snapshot, List<Actor> actors) {
        return buildShared(snapshot, actors, SEPARATION);
    }

    private static AvoidanceSnapshot.Build buildShared(
        Metadata snapshot, List<Actor> actors, Separation separation) {
        return buildShared(snapshot, actors, separation, false);
    }

    private static AvoidanceSnapshot.Build buildShared(Metadata snapshot, List<Actor> actors,
                                                       Separation separation, boolean jni) {
        var limits = new AvoidanceSnapshot.Limits(COMPARISON_LIMITS.work(),
            COMPARISON_LIMITS.maximumBytes(), COMPARISON_LIMITS.maximumActors(),
            COMPARISON_LIMITS.maximumLeafActors(), COMPARISON_LIMITS.maximumBytes());
        var build = jni ? NativePopulation.build(snapshot, actors, separation, PROJECTION, limits)
                        : AvoidanceSnapshot.build(snapshot, actors, separation, PROJECTION, limits);
        require(build.status() == Status.READY && build.residentBytes() <= build.peakBytes(),
            "bounded native snapshot " + build.status());
        return build;
    }

    private static List<Actor> withDistantActors(List<Actor> members, double time) {
        var actors = new ArrayList<>(members);
        for (int z = 0; z < 8; ++z) {
            for (int x = 0; x < 8; ++x) {
                var state =
                    new State(new Vec3(x * 4 - 14, 24, z * 4 - 14), ZERO, OptionalLong.empty(), 0);
                actors.add(actor(
                    new Observation(actors.size() + 1, WORLD, 1, time, state, Optional.empty()),
                    false));
            }
        }
        return actors;
    }

    private static void compareProofs(String label, AvoidanceSnapshot.Build build,
        Supplier<Report> rebuild, Function<AvoidanceSnapshot, Report> borrow) {
        final int attempts = 4;
        long rawWork = 0, sharedWork = build.work(), rawPeak = 0, scratchPeak = 0;
        try (var snapshot = build.snapshot().orElseThrow()) {
            for (int i = 0; i < attempts; ++i) {
                var raw = rebuild.get();
                var shared = borrow.apply(snapshot);
                require(raw.status() == Status.READY && shared.status() == raw.status(),
                    "proof parity " + label);
                rawWork += raw.work();
                sharedWork += shared.work();
                rawPeak = Math.max(rawPeak, raw.peakBytes());
                scratchPeak = Math.max(scratchPeak, shared.peakBytes());
            }
        }
        long sharedPeak = Math.max(build.peakBytes(), build.residentBytes() + scratchPeak);
        require(sharedWork < rawWork && scratchPeak < rawPeak,
            "reuse avoids repeat index work and scratch");
        System.out.printf("group %s attempts=%d rawWork=%d sharedWork=%d buildWork=%d rawPeak=%d "
                + "sharedPeak=%d buildPeak=%d resident=%d scratchPeak=%d%n",
            label, attempts, rawWork, sharedWork, build.work(), rawPeak, sharedPeak,
            build.peakBytes(), build.residentBytes(), scratchPeak);
    }

    private static void expectSnapshotAccessRefusal(Runnable proof) {
        try {
            proof.run();
            throw new AssertionError("Expected snapshot access refusal");
        } catch (IllegalStateException expected) {
            require(expected.getMessage().contains("avoidance snapshot"),
                "snapshot enforces its lifetime");
        }
    }

    private static void sharedStarts(List<Actor> actors, List<Member> members) {
        var populated = withDistantActors(actors, SNAPSHOT.sampledAt());
        var expected = epoch(SNAPSHOT);
        compareProofs("start", buildShared(SNAPSHOT, populated),
            ()
                -> GroupStart.verify(SNAPSHOT, populated, members, SEPARATION, COMPARISON_LIMITS),
            snapshot -> GroupStart.verify(snapshot, expected, members, PROOF_LIMITS));
        var handle = buildShared(SNAPSHOT, actors).snapshot().orElseThrow();
        try (handle) {
            CompletableFuture
                .runAsync(()
                              -> expectSnapshotAccessRefusal(
                                  () -> GroupStart.verify(handle, expected, members, PROOF_LIMITS)))
                .join();
            var different = new Revision(
                expected.population().identity(), expected.population().revision() + 1);
            var stale = new ProofEpoch(expected.world(), different, expected.frame());
            require(
                GroupStart.verify(handle, stale, members, PROOF_LIMITS).status() == Status.STALE,
                "the same handle cannot certify a different population revision");
        }
        expectSnapshotAccessRefusal(
            () -> GroupStart.verify(handle, expected, members, PROOF_LIMITS));
    }

    private record TraceMotion(double accelerationX, double accelerationZ) {
        Vec3 point(double elapsed) {
            return new Vec3(2 * elapsed + .5 * accelerationX * elapsed * elapsed, 2,
                .5 * accelerationZ * elapsed * elapsed);
        }

        AvoidanceTrace.Trace trace(Observation self, Revision frame, double duration) {
            var terminal = new State(point(duration),
                new Vec3(2 + accelerationX * duration, 0, accelerationZ * duration),
                OptionalLong.empty(), 0);
            // All fixture trajectories are monotone over their complete interval.
            return new AvoidanceTrace.Trace(self, frame, terminal, 0, duration, ERROR,
                (begin, end, available)
                    -> new SeparationProof.BoundsResult(
                        Status.READY, new Bounds(point(begin), point(end)), 1));
        }
    }

    private static void externalTrace() {
        var self =
            observe(1, new State(new Vec3(0, 2, 0), new Vec3(2, 0, 0), OptionalLong.empty(), 0));
        var peer = observe(2, new State(new Vec3(2.2, 2, 0), ZERO, OptionalLong.empty(), 0));
        var actors = List.of(actor(self, true), actor(peer, false));
        var separation = new Separation(2, .25, .25, .04);
        for (boolean jni : List.of(false, true)) {
            try (var handle =
                     buildShared(SNAPSHOT, actors, separation, jni).snapshot().orElseThrow()) {
                externalTrace(actors, handle, self, separation, jni);
            }
        }
    }

    private static void externalTrace(List<Actor> actors, AvoidanceSnapshot handle,
                                      Observation self, Separation separation, boolean jni) {
        var frame = SNAPSHOT.frame();
        var brake = new TraceMotion(-2, 0);
        var stop = brake.trace(self, frame, 1);
        verifyExternal(SNAPSHOT, actors, handle, separation,
            new TraceMotion(0, 0).trace(self, frame, 2), LIMITS, Status.UNSUPPORTED);
        verifyExternal(SNAPSHOT, actors, handle, separation,
            new TraceMotion(0, 4).trace(self, frame, 2), LIMITS, Status.READY);
        verifyExternal(SNAPSHOT, actors, handle, separation, stop, LIMITS, Status.READY);

        var changed = new Observation(self.body(), self.source(), self.version() + 1, self.time(),
            self.state(), self.owner());
        verifyExternal(SNAPSHOT, actors, handle, separation, brake.trace(changed, frame, 1), LIMITS,
            Status.STALE);
        verifyExternal(SNAPSHOT, actors, handle, separation,
            brake.trace(self, new Revision(3, 2), 1), LIMITS, Status.INVALID);
        var narrow = new Metadata(WORLD, SNAPSHOT.population(), frame,
            new Bounds(new Vec3(-1, 1, -1), new Vec3(3, 3, 1)), 0, 0);
        try (var narrowHandle =
                 buildShared(narrow, actors, separation, jni).snapshot().orElseThrow()) {
            verifyExternal(
                narrow, actors, narrowHandle, separation, stop, LIMITS, Status.UNSUPPORTED);
        }
        var missing = new AvoidanceTrace.Trace(self, frame, stop.terminal(), 0, 1, ERROR,
            (begin, end,
                available) -> new SeparationProof.BoundsResult(Status.MISSING_DATA, null, 1));
        verifyExternal(SNAPSHOT, actors, handle, separation, missing, LIMITS, Status.MISSING_DATA);
        var malformed = new AvoidanceTrace.Trace(self, frame, stop.terminal(), 0, 1, ERROR,
            (begin, end, available)
                -> new SeparationProof.BoundsResult(
                    Status.READY, new Bounds(new Vec3(0, 2, 0), new Vec3(0, 2, 0)), 1));
        verifyExternal(
            SNAPSHOT, actors, handle, separation, malformed, LIMITS, Status.CALLBACK_FAILURE);
        verifyExternal(SNAPSHOT, actors, handle, separation, stop, limits(1, LIMITS.maximumBytes()),
            Status.WORK_LIMIT);
        verifyExternal(SNAPSHOT, actors, handle, separation, stop, limits(LIMITS.work(), 1),
            Status.MEMORY_LIMIT);
    }

    private record
        TraceFixture(List<Actor> actors, Separation separation, AvoidanceTrace.Trace trace) {
        AvoidanceSnapshot snapshot() {
            return buildShared(SNAPSHOT, actors, separation, true).snapshot().orElseThrow();
        }
        AvoidanceTrace.Trace tracing(SeparationProof.BoundsQuery query) {
            return new AvoidanceTrace.Trace(trace.observation(), trace.frame(), trace.terminal(),
                                            trace.actorIndex(), trace.duration(),
                                            trace.trackingError(), query);
        }
    }

    private static TraceFixture traceFixture() {
        var self =
            observe(1, new State(new Vec3(0, 2, 0), new Vec3(2, 0, 0), OptionalLong.empty(), 0));
        var peer = observe(2, new State(new Vec3(2.2, 2, 0), ZERO, OptionalLong.empty(), 0));
        var actors = List.of(actor(self, true), actor(peer, false));
        return new TraceFixture(actors, new Separation(2, .25, .25, .04),
                                new TraceMotion(-2, 0).trace(self, SNAPSHOT.frame(), 1));
    }

    private static void traceResources() {
        var f = traceFixture();
        var stamp = epoch(SNAPSHOT);
        var raw = AvoidanceTrace.verify(SNAPSHOT, f.actors(), f.trace(), f.separation(), LIMITS);
        var copied = AvoidanceTrace.verify(SNAPSHOT, f.actors(), f.trace(), f.separation(),
                                           limits(raw.work(), raw.peakBytes()));
        require(raw.status() == Status.READY && raw.equals(copied),
                "raw snapshot and proof share the measured cap");
        require(AvoidanceTrace
                        .verify(SNAPSHOT, f.actors(), f.trace(), f.separation(),
                                limits(raw.work(), raw.peakBytes() - 1))
                        .status() == Status.MEMORY_LIMIT,
                "raw peak accepts exactly its charged bytes");
        try (var handle = f.snapshot()) {
            var baseline = AvoidanceTrace.verify(handle, stamp, f.trace(), PROOF_LIMITS);
            require(baseline.status() == Status.READY && baseline.peakBytes() > 0 &&
                        raw.work() > baseline.work() && raw.peakBytes() > baseline.peakBytes(),
                    "borrowing removes index construction from this grant");
            var limits = new ProofLimits(baseline.work(), baseline.peakBytes(), 1, 3, 12);
            require(baseline.equals(AvoidanceTrace.verify(handle, stamp, f.trace(), limits)),
                    "shared proof accepts the exact work and memory grant");
            var shortWork = new ProofLimits(limits.work() - 1, limits.maximumBytes(), 1, 3, 12);
            var shortMemory = new ProofLimits(limits.work(), limits.maximumBytes() - 1, 1, 3, 12);
            require(AvoidanceTrace.verify(handle, stamp, f.trace(), shortWork).status() ==
                            Status.WORK_LIMIT &&
                        AvoidanceTrace.verify(handle, stamp, f.trace(), shortMemory).status() ==
                            Status.MEMORY_LIMIT,
                    "one unit short refuses");
            var calls = new AtomicInteger();
            var overdraw = f.tracing((begin, end, available) -> {
                calls.incrementAndGet();
                var valid = f.trace().bounds().bounds(begin, end, available);
                return new SeparationProof.BoundsResult(Status.READY, valid.bounds(),
                                                        available + 1);
            });
            var refusal = AvoidanceTrace.verify(handle, stamp, overdraw, PROOF_LIMITS);
            require(refusal.status() == Status.WORK_LIMIT && calls.get() == 1,
                    "callback may spend only the host's remaining grant");
            var forbidden = f.tracing((begin, end, available) -> {
                throw new AssertionError("Unadmitted proof attempted a callback");
            });
            var noMember = new ProofLimits(limits.work(), limits.maximumBytes(), 0, 3, 12);
            require(AvoidanceTrace.verify(handle, stamp, forbidden, noMember).status() ==
                        Status.MEMORY_LIMIT,
                    "at least one permitted trace is required");
            var straight = new TraceMotion(0, 0).trace(f.trace().observation(), stamp.frame(), 2);
            var noNeighbors = new ProofLimits(PROOF_LIMITS.work(), PROOF_LIMITS.maximumBytes(), 1,
                                              0, PROOF_LIMITS.maximumSubdivision());
            require(AvoidanceTrace.verify(handle, stamp, straight, noNeighbors).status() ==
                        Status.MEMORY_LIMIT,
                    "candidate exhaustion refuses rather than treating the neighbor as absent");
            var stale = new ProofEpoch(
                stamp.world(),
                new Revision(stamp.population().identity(), stamp.population().revision() + 1),
                stamp.frame());
            require(AvoidanceTrace.verify(handle, stale, forbidden, PROOF_LIMITS).status() ==
                        Status.STALE,
                    "wrong population epoch refuses before any callback");
            System.out.printf("Independent trace: raw work=%d bytes=%d, shared work=%d bytes=%d%n",
                              raw.work(), raw.peakBytes(), baseline.work(), baseline.peakBytes());
        }
    }

    private static void traceOwnership() throws InterruptedException {
        var f = traceFixture();
        var stamp = epoch(SNAPSHOT);
        try (var handle = f.snapshot()) {
            var seen = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        AvoidanceTrace.verify(handle, stamp, f.trace(), PROOF_LIMITS);
                    } catch (Throwable error) {
                        seen.set(error);
                    }
                })
                .join();
            require(seen.get() instanceof WrongThreadException,
                    "snapshot stays on its owner thread");
            var cause = new IllegalArgumentException("host bound failure");
            var failure = f.tracing((begin, end, available) -> { throw cause; });
            for (Runnable verify : List.<Runnable>of(
                     ()
                         -> AvoidanceTrace.verify(handle, stamp, failure, PROOF_LIMITS),
                     ()
                         -> AvoidanceTrace.verify(SNAPSHOT, f.actors(), failure, f.separation(),
                                                  LIMITS))) {
                try {
                    verify.run();
                    throw new AssertionError("The original callback error must be reported");
                } catch (IllegalStateException error) {
                    require(error.getCause() == cause, "preserve the original host exception");
                }
            }
            var guarded = f.tracing((begin, end, available) -> {
                var nested = AvoidanceTrace.verify(handle, stamp, f.trace(), PROOF_LIMITS);
                require(nested.status() == Status.REENTRANT && nested.work() == 0,
                        "a nested proof cannot borrow the snapshot");
                return f.trace().bounds().bounds(begin, end, available);
            });
            require(AvoidanceTrace.verify(handle, stamp, guarded, PROOF_LIMITS).status() ==
                        Status.READY,
                    "proof can be used again after a failed callback");
        }
    }

    private static void verifyExternal(Metadata snapshot, List<Actor> actors,
        AvoidanceSnapshot handle, Separation separation, AvoidanceTrace.Trace trace, Limits limits,
        Status expected) {
        var result = AvoidanceTrace.verify(snapshot, actors, trace, separation, limits);
        var grant = new ProofLimits(limits.work(), limits.maximumBytes(), 1,
            limits.maximumNeighbors(), limits.maximumSubdivision());
        var borrowed = AvoidanceTrace.verify(handle, epoch(snapshot), trace, grant);
        require(borrowed.status() == expected && borrowed.work() <= grant.work()
                && borrowed.peakBytes() <= grant.maximumBytes(),
            "expected borrowed independent actor proof " + expected);
        require(result.status() == expected && result.work() <= limits.work()
                && result.peakBytes() <= limits.maximumBytes(),
            "expected independent actor proof " + expected + " got " + result);
    }

    private static VolumeRequest flyingRequest() {
        var initial = new State(new Vec3(6, 4, 4), ZERO, OptionalLong.empty(), 0);
        var goal = new State(new Vec3(2, 4, 4), ZERO, OptionalLong.empty(), 0);
        var fixture = VolumeContract.fixture(1024, 32, goal);
        var domain = new VolumeRequest.Domain(
            ZERO, fixture.domain().localBounds(), fixture.domain().maximumDepth());
        return new VolumeRequest(WORLD, new Revision(4, 2), 2, domain, fixture.gravity(), initial,
            goal, List.of(new VolumeRequest.Variant(ZERO, 0)), fixture.moves(), fixture.settings(),
            fixture.limits());
    }

    private static final VolumeHost VOLUME_WORLD = new VolumeHost() {
        @Override
        public Classification classify(Bounds bounds, long available) {
            return new Classification(Status.READY, Region.FREE, 1);
        }

        @Override
        public MovementValidator.Validation validate(
            long body, MovementPhase phase, Bounds bounds, long available) {
            require(body == 2 && phase.initial().support().isEmpty()
                    && phase.terminal().support().isEmpty() && insideVolume(bounds.minimum())
                    && insideVolume(bounds.maximum()),
                "native Volume phase stays in free space");
            return new MovementValidator.Validation(Status.READY, 1);
        }
    };

    private static boolean insideVolume(Vec3 point) {
        return point.x() >= 0 && point.x() <= 16 && point.y() >= 0 && point.y() <= 16
            && point.z() >= 0 && point.z() <= 16;
    }

    private static NavigationSession openFlying(VolumePlanner planner, VolumeRequest request) {
        var input = new VolumePlanner.SessionInput(
            request, new Revision(7, 1), new Revision(8, 1), 1 << 20, 8);
        return planner.openSession(input, VOLUME_WORLD, VOLUME_WORLD::validate);
    }

    private static MovementExecution admitFlying(NavigationSession session) {
        var report = session.report().plan();
        for (int slice = 0; slice < 64 && report.status() == Status.PLANNING; ++slice) {
            report = session.advance(8).plan();
        }
        require(
            report.status() == Status.READY && report.phases() == 1, "one-phase Volume Session");
        var admitted = session.admit(new Revision(6, 2), 4096);
        require(admitted.status() == Status.READY && admitted.committed(),
            "install the Volume Session authority");
        return session.execution();
    }

    private static void journey(
        MovementPreparation planner, VolumePlanner volume, Scenario scenario) {
        boolean crossing = scenario == Scenario.CROSSING;
        boolean held = scenario == Scenario.HOLDING;
        boolean mixed = volume != null;
        var flying = mixed ? flyingRequest() : null;
        var first = request(1, -2, 2, crossing ? 0 : -2);
        var second = request(2, 2, held ? 2 : -2, crossing ? 0 : 2);
        GroundHost validator = new GroundHost() {
            @Override
            public Sample sample(int polygon, Vec3 point, long available) {
                throw new AssertionError("Declared sequence needs no mesh sampler");
            }

            @Override
            public Validation validate(
                long body, MovementPhase phase, Bounds bounds, long available) {
                require((body == 1 || body == 2) && phase.initial().support().isPresent()
                        && phase.terminal().support().isPresent() && bounds.minimum().y() == 0
                        && bounds.maximum().y() == 0,
                    "native phase remains supported");
                return new Validation(Status.READY, 1);
            }
        };
        try (var left = planner.prepare(first, validator);
            var right = mixed ? null : planner.prepare(second, validator);
            var session = mixed ? openFlying(volume, flying) : null) {
            var owners = List.of(left.admit(new Revision(6, 1)),
                mixed ? admitFlying(session) : right.admit(new Revision(6, 2)));
            var current = List.of(
                observe(1, first.start()), observe(2, mixed ? flying.start() : second.start()));
            var actors = List.of(actor(current.get(0), true), actor(current.get(1), true));
            var commands = new ArrayList<Command>(owners.size());
            var members = new ArrayList<Member>(owners.size());
            for (int i = 0; i < owners.size(); ++i) {
                var command = owners.get(i).propose(current.get(i), STEP).command().orElseThrow();
                require(command.kind() == CommandKind.BEGIN && current.get(i).owner().isEmpty(),
                    "proposal precedes publication");
                commands.add(command);
                members.add(
                    new Member(owners.get(i), command.execution(), command.sequence(), i, ERROR));
            }
            verify(actors, members, LIMITS, crossing ? Status.UNSUPPORTED : Status.READY);
            if (mixed && scenario == Scenario.BRAKING) {
                sharedStarts(actors, members);
            }
            if (scenario == Scenario.WORLD_CHANGED) {
                refuseChangedWorld(session, owners, commands, current, actors, members);
                return;
            }
            if (crossing) {
                for (int i = 0; i < owners.size(); ++i) {
                    var declined =
                        receipt(commands.get(i), Disposition.DECLINED, Optional.of(current.get(i)));
                    require(owners.get(i).acknowledge(declined).authority() == Authority.FREE,
                        "refused lot has no host effects");
                }
                return;
            }
            var member = members.get(1);
            var wrongKey = new Member(member.owner(), member.execution(), member.sequence() + 1,
                member.actorIndex(), member.trackingError());
            verify(actors, List.of(members.getFirst(), wrongKey), LIMITS, Status.STALE);
            var obsolete = current.get(1);
            var revised = new Observation(obsolete.body(), obsolete.source(),
                obsolete.version() + 1, obsolete.time(), obsolete.state(), obsolete.owner());
            verify(List.of(actors.get(0), actor(revised, true)), members, LIMITS, Status.STALE);
            verify(actors, members, limits(1, LIMITS.maximumBytes()), Status.WORK_LIMIT);
            verify(actors, members, limits(LIMITS.work(), 1), Status.MEMORY_LIMIT);
            var outside = observe(3, new State(new Vec3(0, 0, -2), ZERO, OptionalLong.empty(), 0));
            verify(List.of(actors.get(0), actors.get(1), actor(outside, false)), members, LIMITS,
                Status.UNSUPPORTED);

            current = List.of(
                begin(current.get(0), commands.get(0)), begin(current.get(1), commands.get(1)));
            int uncertain = mixed ? 1 : 0;
            Runnable closeOwner = mixed ? session::close : left::close;
            var unknown = receipt(commands.get(uncertain), Disposition.UNKNOWN, Optional.empty());
            require(owners.get(uncertain).acknowledge(unknown).authority() == Authority.UNKNOWN,
                "unknown begin retains its body");
            expectRetained(closeOwner);
            verify(actors, members, LIMITS, Status.REFUSED);
            settle(owners, commands, current);

            if (scenario == Scenario.BRAKING || held) {
                current = drive(owners, commands, current, 4);
                stop(owners, commands, current, uncertain, closeOwner, held,
                    mixed ? List.of(validator::validate, VOLUME_WORLD::validate) : List.of());
                return;
            }
            current = drive(owners, commands, current, 16);
            for (int i = 0; i < owners.size(); ++i) {
                var report = owners.get(i).report();
                var end = report.arrival().orElseThrow();
                require(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                        && end.equals(current.get(i)) && end.time() == 2 && end.owner().isEmpty()
                        && Math.abs(end.state().position().x() - (i == 0 || mixed ? 2 : -2))
                            < ERROR,
                    "receipt-backed arrival for both bodies");
            }
        }
    }

    private static void refuseChangedWorld(NavigationSession session,
        List<MovementExecution> owners, List<Command> commands, List<Observation> before,
        List<Actor> actors, List<Member> members) {
        var live = new Revision(WORLD.identity(), WORLD.revision() + 1);
        require(session.publishWorld(live) == Status.READY
                && session.report().snapshotWorld().equals(WORLD),
            "only the Session's live world changes");
        verify(actors, members, LIMITS, Status.STALE);
        try (var handle = buildShared(SNAPSHOT, actors).snapshot().orElseThrow()) {
            require(GroupStart.verify(handle, epoch(SNAPSHOT), members, PROOF_LIMITS).status()
                    == Status.STALE,
                "snapshot epoch also requires the Session's current physical world");
        }
        var pending = owners.get(1).propose(before.get(1), STEP);
        require(pending.command().isEmpty()
                && pending.report().pendingSequence() == commands.get(1).sequence(),
            "failed proof leaves the same pending effect");
        var old = before.get(1);
        var updated = new Observation(
            old.body(), live, old.version() + 1, old.time(), old.state(), old.owner());
        var observed = List.of(before.getFirst(), updated);
        for (int i = 0; i < owners.size(); ++i) {
            var declined =
                receipt(commands.get(i), Disposition.DECLINED, Optional.of(observed.get(i)));
            var report = owners.get(i).acknowledge(declined);
            require(report.authority() == Authority.FREE && report.pendingSequence() == 0,
                "decline the exact unpublished effect under its existing authority");
        }
    }

    private static List<Observation> drive(List<MovementExecution> owners, List<Command> commands,
        List<Observation> current, int ticks) {
        for (int tick = 0; tick < ticks; ++tick) {
            commands.clear();
            var staged = new ArrayList<Observation>(owners.size());
            for (int i = 0; i < owners.size(); ++i) {
                var owner = owners.get(i);
                var command = owner.propose(current.get(i), STEP).command().orElseThrow();
                require(command.kind() == CommandKind.ADVANCE, "common-clock advance");
                commands.add(command);
                staged.add(advance(owner, command, current.get(i)));
            }
            require(staged.get(0).time() == staged.get(1).time(), "same observed clock");
            current = List.copyOf(staged);
            settle(owners, commands, current);
        }
        return current;
    }

    private static Vec3 brakePosition(State state, double time) {
        var p = state.position();
        double moving = Math.min(time, BRAKE);
        return new Vec3(
            p.x() + state.velocity().x() * moving * (1 - moving / (2 * BRAKE)), p.y(), p.z());
    }

    private static State applyBraking(State initial) {
        var position = initial.position();
        double x = position.x();
        double velocity = initial.velocity().x();
        for (double time = STEP; time <= STOP_DURATION; time += STEP) {
            double next = time < BRAKE ? initial.velocity().x() * (1 - time / BRAKE) : 0;
            x += (velocity + next) * STEP / 2;
            velocity = next;
        }
        return new State(new Vec3(x, position.y(), position.z()), new Vec3(velocity, 0, 0),
            initial.support(), initial.hostState());
    }

    private static GroupStop.Member brakeMember(
        MovementExecution owner, Command applied, Observation observation, int index) {
        var initial = observation.state();
        var terminal = new State(
            brakePosition(initial, STOP_DURATION), ZERO, initial.support(), initial.hostState());
        return new GroupStop.Member(owner, applied.execution(), applied.sequence(), index, ERROR,
            terminal, (begin, end, work) -> {
                require(
                    begin >= 0 && begin <= end && end <= STOP_DURATION, "closed trace interval");
                var a = brakePosition(initial, begin);
                var b = brakePosition(initial, end);
                return new SeparationProof.BoundsResult(
                    Status.READY, a.x() <= b.x() ? new Bounds(a, b) : new Bounds(b, a), 1);
            });
    }

    private static void verifyStop(Metadata snapshot, List<Actor> actors,
        List<GroupStop.Member> members, Limits limits, Status expected) {
        var proof = GroupStop.verify(snapshot, actors, members, STOP_DURATION, SEPARATION, limits);
        require(proof.status() == expected && proof.work() <= limits.work()
                && proof.peakBytes() <= limits.maximumBytes(),
            "expected bounded stop proof " + expected + " got " + proof);
    }

    private static void stop(List<MovementExecution> owners, List<Command> commands,
        List<Observation> current, int uncertain, Runnable closeOwner, boolean held,
        List<MovementValidator> physics) {
        var time = current.getFirst().time();
        var snapshot = new Metadata(
            WORLD, new Revision(2, 2), SNAPSHOT.frame(), SNAPSHOT.coverage(), time, time);
        var actors = List.of(actor(current.get(0), true), actor(current.get(1), true));
        var first = brakeMember(owners.get(0), commands.get(0), current.get(0), 0);
        var second = brakeMember(owners.get(1), commands.get(1), current.get(1), 1);
        var members = List.of(first, second);
        require(current.getFirst().state().velocity().x() > 0
                && (held ? current.get(1).state().velocity().equals(ZERO)
                         : current.get(1).state().velocity().x() < 0),
            "physical boundary includes a moving or held second actor");
        if (!held) {
            var old = current.getFirst();
            var revised = new Observation(
                old.body(), old.source(), old.version() + 1, time, old.state(), old.owner());
            verifyStop(snapshot, List.of(actor(revised, true), actors.get(1)), members, LIMITS,
                Status.STALE);
            verifyStop(
                snapshot, actors, members, limits(1, LIMITS.maximumBytes()), Status.WORK_LIMIT);
            boolean mixed = !physics.isEmpty();
            var narrow = new Metadata(WORLD, snapshot.population(), snapshot.frame(),
                new Bounds(new Vec3(-2, -1, -3), mixed ? new Vec3(8, 5, 5) : new Vec3(2, 1, 3)),
                time, time);
            verifyStop(narrow, actors, members, LIMITS, Status.UNSUPPORTED);
            var outsider = new Observation(3, WORLD, 1, time, first.terminal(), Optional.empty());
            verifyStop(snapshot, List.of(actors.get(0), actors.get(1), actor(outsider, false)),
                members, LIMITS, Status.UNSUPPORTED);
            var stale = new GroupStop.Member(second.owner(), second.execution(),
                second.receiptSequence() + 1, second.actorIndex(), second.trackingError(),
                second.terminal(), second.trace());
            verifyStop(snapshot, actors, List.of(first, stale), LIMITS, Status.STALE);
            var invalid = new State(
                first.terminal().position(), new Vec3(1, 0, 0), first.terminal().support(), 0);
            var movingTerminal =
                new GroupStop.Member(first.owner(), first.execution(), first.receiptSequence(),
                    first.actorIndex(), first.trackingError(), invalid, first.trace());
            verifyStop(snapshot, actors, List.of(movingTerminal, second), LIMITS, Status.INVALID);
            var marker = new IllegalStateException("missing trace interval");
            var failing = new GroupStop.Member(first.owner(), first.execution(),
                first.receiptSequence(), first.actorIndex(), first.trackingError(),
                first.terminal(), (begin, end, work) -> { throw marker; });
            try {
                GroupStop.verify(
                    snapshot, actors, List.of(failing, second), STOP_DURATION, SEPARATION, LIMITS);
                throw new AssertionError("Expected callback failure");
            } catch (IllegalStateException failure) {
                require(
                    failure.getCause() == marker, "native callback failure preserves its cause");
            }
        }
        verifyStop(snapshot, actors, members, LIMITS, Status.READY);
        if (!physics.isEmpty()) {
            var populated = withDistantActors(actors, time);
            var expected = epoch(snapshot);
            compareProofs("stop", buildShared(snapshot, populated),
                ()
                    -> GroupStop.verify(
                        snapshot, populated, members, STOP_DURATION, SEPARATION, COMPARISON_LIMITS),
                handle -> GroupStop.verify(handle, expected, members, STOP_DURATION, PROOF_LIMITS));
            var oldActor = actors.getFirst().observation();
            var stale = new Observation(oldActor.body(), oldActor.source(), oldActor.version() + 1,
                time, oldActor.state(), oldActor.owner());
            try (var handle = buildShared(snapshot, List.of(actor(stale, true), actors.get(1)))
                     .snapshot()
                     .orElseThrow()) {
                require(GroupStop.verify(handle, expected, members, STOP_DURATION, PROOF_LIMITS)
                            .status()
                        == Status.STALE,
                    "the shared proof compares exact observed receipts");
            }
        }
        for (int i = 0; i < physics.size(); ++i) {
            var before = current.get(i);
            var trace = members.get(i);
            var applied = commands.get(i).phase();
            var brake = new MovementPhase(before.state(), trace.terminal(), applied.model(),
                STOP_DURATION, 0, applied.contact());
            var bounds = trace.trace().bounds(0, STOP_DURATION, 8).bounds();
            require(
                physics.get(i).validate(before.body(), brake, bounds, 8).status() == Status.READY,
                "host certifies the physical brakes in both domains");
        }
        commands.clear();
        var staged = new ArrayList<Observation>(owners.size());
        for (int i = 0; i < owners.size(); ++i) {
            var owner = owners.get(i);
            var before = current.get(i);
            var member = members.get(i);
            require(owner.requestInterruption().interruptionRequested(), "explicit stop request");
            var command = owner.propose(before, STEP).command().orElseThrow();
            require(command.kind() == CommandKind.INTERRUPT
                    && command.sequence() == member.receiptSequence() + 1
                    && command.before().equals(before)
                    && command.execution().equals(member.execution()),
                "publish only the stop belonging to the proved boundary");
            commands.add(command);
            var stopped = applyBraking(before.state());
            require(
                stopped.equals(member.terminal()), "host integrates the proved braking and hold");
            staged.add(new Observation(before.body(), before.source(), before.version() + 1,
                time + STOP_DURATION, stopped, Optional.empty()));
        }
        var observed = List.copyOf(staged);
        var unknown = receipt(commands.get(uncertain), Disposition.UNKNOWN, Optional.empty());
        var unresolvedOwner = owners.get(uncertain);
        require(unresolvedOwner.acknowledge(unknown).authority() == Authority.UNKNOWN,
            "unknown stop pins owner");
        expectRetained(closeOwner);
        require(unresolvedOwner.propose(observed.get(uncertain), STEP).command().isEmpty(),
            "no duplicate stop effect");
        settle(owners, commands, observed);
        for (var owner : owners) {
            require(owner.report().phase() == Phase.INTERRUPTED
                    && owner.report().authority() == Authority.FREE
                    && owner.report().arrival().isEmpty(),
                "observed stop releases the individual authority");
        }
        require(observed.getFirst().time() == 1 && observed.get(1).time() == 1
                && (!held || observed.get(1).state().equals(current.get(1).state())),
            "common rest deadline and held body");
    }

    private static void settle(
        List<MovementExecution> owners, List<Command> commands, List<Observation> current) {
        for (int i = 0; i < owners.size(); ++i) {
            owners.get(i).acknowledge(
                receipt(commands.get(i), Disposition.APPLIED, Optional.of(current.get(i))));
        }
    }

    private static Observation begin(Observation before, Command command) {
        return new Observation(before.body(), before.source(), before.version() + 1, before.time(),
            before.state(), Optional.of(command.execution()));
    }

    private static Observation advance(
        MovementExecution owner, Command command, Observation before) {
        var samples = references(owner, command);
        double dt = command.end() - command.begin();
        double a = samples.begin().acceleration().x();
        double b = samples.end().acceleration().x();
        var p = before.state().position();
        var v = before.state().velocity();
        var position = new Vec3(p.x() + v.x() * dt + (2 * a + b) * dt * dt / 6, p.y(), p.z());
        var velocity = new Vec3(v.x() + (a + b) * dt / 2, v.y(), v.z());
        var state =
            new State(position, velocity, before.state().support(), before.state().hostState());
        return new Observation(before.body(), before.source(), before.version() + 1,
            before.time() + dt, state, command.finalAdvance() ? Optional.empty() : before.owner());
    }

    private static Receipt receipt(
        Command command, Disposition disposition, Optional<Observation> observed) {
        return new Receipt(command.execution(), command.sequence(), disposition, Issue.NONE,
            Status.READY, observed);
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
