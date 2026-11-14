// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.movement.BoundEngagement;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.execution.BoundStop;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementEngagement;
import rgn.movement.MovementEngagement.EngagementException;
import rgn.movement.MovementModel;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.NavigationStop;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Public snapshots are consumed by the same native coordination and stop-recovery owners. */
public final class JniPublicExecutionSnapshotsContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final MovementEngagement.Limits CAPTURE =
        new MovementEngagement.Limits(BYTES, 0);
    private static final NavigationStop.Limits STOP = new NavigationStop.Limits(BYTES, 0);
    private static final MovementEngagement.QueryLimits QUERY =
        new MovementEngagement.QueryLimits(WORK, BYTES);
    private static final NativeInputs.Limits INPUTS =
        new NativeInputs.Limits(16, 4096, BYTES, BYTES);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable call) {
        try {
            call.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static void refusal(Status status, Runnable call) {
        try {
            call.run();
        } catch (EngagementException error) {
            require(error.status() == status, "engagement diagnostic " + error.status());
            return;
        } catch (ExecutionException error) {
            require(error.status() == status, "stop diagnostic " + error.status());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    private static final class Fixture implements AutoCloseable {
        final NativeExecution.Owner owner;
        final ExecutionDriver driver;
        final AutoCloseable roots;
        boolean closed;
        Fixture(int kind) {
            if (kind < 2) {
                var source = new JniSessionContract.Fixture("rgn.lpastar");
                var initial = JniSteeringExecutionContract.driver(false).current;
                driver = new ExecutionDriver(initial.body(), initial.source(),
                                             JniMovementSourceContract.state(0));
                if (kind == 0) {
                    var request = source.context.agent(initial.body(), BYTES)
                                      .request()
                                      .orElseThrow()
                                      .usingProfile(source.profile)
                                      .in(source.live)
                                      .from(JniMovementSourceContract.state(0))
                                      .goal(JniMovementSourceContract.state(2));
                    var plan =
                        request.open(new Revision(17, 1), new NativePlan.Limits(WORK, BYTES, BYTES))
                            .plan()
                            .orElseThrow();
                    for (int i = 0; plan.report().status() == Status.PLANNING && i < 32; ++i)
                        plan.advance(1024);
                    require(plan.admit(new Revision(500, 1)).committed(), "static admission");
                    owner = plan;
                    roots = () -> {
                        plan.close();
                        request.close();
                        source.close();
                    };
                } else {
                    var session = source.open();
                    JniExecutionContract.ready(session);
                    JniExecutionContract.admit(session);
                    owner = session;
                    roots = source;
                }
            } else {
                var registry = JniSteeringExecutionContract.registry();
                var profile = JniSteeringExecutionContract.profile(Optional.empty(), false);
                var model = JniSteeringExecutionContract.model();
                driver = JniSteeringExecutionContract.driver(false);
                owner = JniSteeringExecutionContract.owner(NativeSteeringExecution.create(
                    profile, registry, model, new JniSteeringExecutionContract.World(),
                    new NativeSteeringExecution.Attempt(
                        driver.current, 1, new Revision(500, 1), Optional.empty(),
                        JniSteeringExecutionContract.direct("rgn.seek", driver.current)),
                    new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS));
                roots = () -> {
                    owner.close();
                    model.close();
                    profile.close();
                    registry.close();
                };
            }
        }
        void begin() { JniExecutionContract.begin(owner, driver); }
        void stop() { JniExecutionContract.stop(owner, driver); }
        @Override
        public void close() throws Exception {
            if (closed)
                return;
            var state = JniExecutionContract.snapshot(owner.execution());
            if (state.authority() != Authority.FREE)
                stop();
            roots.close();
            closed = true;
        }
    }
    private static void composition() throws Exception {
        for (int kind = 0; kind < 3; ++kind) {
            MovementEngagement held;
            NavigationStop proof;
            try (var f = new Fixture(kind)) {
                require(f.owner.engagement(CAPTURE).isEmpty() && f.owner.stopped(STOP).isEmpty(),
                        "no snapshot before applied receipt");
                f.begin();
                held = f.owner.engagement(CAPTURE).orElseThrow();
                require(held.info().observation().equals(f.driver.current) &&
                            held.info().receiptSequence() > 0,
                        "copied actual receipt facts");
                var nativeInfo = BoundEngagement.nativeSnapshot(held).inspect();
                require(nativeInfo.handleBytes() == held.info().nativeBytes() &&
                            held.info().wireBytes() == 0,
                        "actual native control; no C wire allocated");
                f.stop();
                proof = f.owner.stopped(STOP).orElseThrow();
                require(proof.info().observation().equals(f.driver.current) &&
                            proof.info().wireBytes() == 0,
                        "sealed applied stop");
            }
            try (held; proof) {
                require(held.bounds(0, held.info().remaining(), QUERY).status() == Status.READY,
                        "retained native model survives original owner/world/profile closure");
            }
            require(held.info().remaining() > 0 && proof.info().observation().owner().isEmpty(),
                    "copied facts survive snapshot closure");
        }
    }
    private static void contracts() throws Exception {
        try (var f = new Fixture(1)) {
            f.begin();
            try (var held = f.owner.engagement(CAPTURE).orElseThrow()) {
                require(held.bounds(-1, .5, QUERY).status() == Status.INVALID &&
                            held.bounds(0, held.info().remaining() + 1, QUERY).bounds().isEmpty(),
                        "interval contract remains native");
                var fake = new MovementEngagement() {
                    @Override
                    public Info info() {
                        return held.info();
                    }
                    @Override
                    public BoundsResult bounds(double begin, double end, QueryLimits limits) {
                        throw new AssertionError("fake bounds called");
                    }
                    @Override
                    public void close() {}
                };
                expect(IllegalArgumentException.class,
                       ()
                           -> NativeAvoidance.Commitment.observed(0, fake, 0, Optional.empty(),
                                                                  Optional.empty()));
                expect(NullPointerException.class,
                       () -> f.owner.engagement((MovementEngagement.Limits)null));
                held.close();
                expect(IllegalStateException.class, () -> BoundEngagement.nativeSnapshot(held));
                expect(IllegalStateException.class, () -> held.bounds(0, 0, QUERY));
            }
            f.stop();
            try (var proof = f.owner.stopped(STOP).orElseThrow()) {
                var fake = new NavigationStop() {
                    @Override
                    public Info info() {
                        return proof.info();
                    }
                    @Override
                    public void close() {}
                };
                expect(IllegalArgumentException.class, () -> BoundStop.nativeProof(fake));
                proof.close();
                expect(IllegalStateException.class, () -> BoundStop.nativeProof(proof));
            }
        }
        try (var f = new Fixture(1)) {
            JniExecutionContract.finish(f.owner, f.driver);
            require(f.owner.stopped(STOP).isEmpty(), "ordinary completion is not a stop proof");
        }
    }
    /** Inject diagnostics around the existing passive host model, not a new physics calculation. */
    private static final class Callbacks implements HostMovementModel.Callbacks {
        final JniSteeringExecutionContract.Passive delegate =
            new JniSteeringExecutionContract.Passive();
        RuntimeException error;
        Runnable action;
        boolean allocate, overdraw;
        QueryContext query;
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext context) {
            return delegate.predict(request, gravity, context);
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double elapsed, QueryContext context) {
            return delegate.sample(candidate, elapsed, context);
        }
        @Override
        public boolean supportsAdvance(double begin, double end) {
            return delegate.supportsAdvance(begin, end);
        }
        @Override
        public HostMovementModel.Result<Bounds>
        bounds(MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
            query = context;
            var result = delegate.bounds(candidate, begin, end, context);
            if (action != null) {
                var next = action;
                action = null;
                next.run();
            }
            if (error != null)
                throw error;
            if (allocate) {
                try {
                    context.allocate(32, 8);
                } catch (IllegalStateException ignored) {
                }
            }
            if (overdraw)
                context.consume(context.remainingWork() + 1);
            return result;
        }
    }
    private static final class Hosted implements AutoCloseable {
        final Callbacks callbacks = new Callbacks();
        final NativeRegistry registry = JniSteeringExecutionContract.registry();
        final NativeProfile profile = JniSteeringExecutionContract.profile(Optional.empty(), false);
        final HostMovementModel model = NativeModel.hosted(
            new Revision(13, 1), true, BYTES, callbacks, HostMovementModel.Capabilities.NONE);
        final ExecutionDriver driver = JniSteeringExecutionContract.driver(true);
        final NativeSteeringExecution owner;
        Hosted() {
            var world = new JniSteeringExecutionContract.World();
            world.hostModel = callbacks.delegate;
            owner = JniSteeringExecutionContract.owner(NativeSteeringExecution.create(
                profile, registry, model, world,
                new NativeSteeringExecution.Attempt(
                    driver.current, 1, new Revision(500, 1), Optional.empty(),
                    new NativeInputs.Composition(JniSteeringExecutionContract.composition(
                        null, new Steering.Epoch(new Revision(99, 1), 0), true))),
                new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS));
            JniExecutionContract.begin(owner, driver);
        }
        @Override
        public void close() {
            callbacks.error = null;
            callbacks.action = null;
            callbacks.allocate = false;
            callbacks.overdraw = false;
            JniExecutionContract.finish(owner, driver);
            owner.close();
            model.close();
            profile.close();
            registry.close();
        }
    }
    private static void ownership() throws Exception {
        try (var f = new Hosted(); var held = f.owner.engagement(CAPTURE).orElseThrow()) {
            var error = new AtomicReference<Throwable>();
            var thread = Thread.ofVirtual().start(() -> {
                try {
                    held.bounds(0, .5, QUERY);
                } catch (Throwable cause) {
                    error.set(cause);
                }
            });
            thread.join();
            require(error.get() instanceof WrongThreadException, "actual native owner thread");
            f.callbacks.action = () -> {
                refusal(Status.REENTRANT, () -> held.bounds(0, .5, QUERY));
                refusal(Status.REENTRANT, held::close);
                refusal(Status.REENTRANT, () -> f.owner.engagement(CAPTURE));
                refusal(Status.REENTRANT, () -> f.owner.stopped(STOP));
                require(held.info().receiptSequence() > 0, "copied facts need no native call");
            };
            require(held.bounds(0, .5, QUERY).status() == Status.READY,
                    "reentrant attempts do not destroy the live snapshot");
            expect(IllegalStateException.class, f.callbacks.query::remainingWork);
            var cause = new IllegalArgumentException("public retained-model bounds");
            f.callbacks.error = cause;
            EngagementException reported = null;
            try {
                held.bounds(0, .5, QUERY);
            } catch (EngagementException failure) {
                reported = failure;
            }
            require(reported != null && reported.status() == Status.CALLBACK_FAILURE &&
                        reported.getCause() == cause,
                    "actual callback cause preserved");
            f.callbacks.error = null;
            require(held.bounds(0, .5, QUERY).status() == Status.READY &&
                        reported.getCause() == cause,
                    "later success does not rewrite the previous failure");
        }
        try (var f = new Fixture(1)) {
            f.begin();
            f.stop();
            try (var proof = f.owner.stopped(STOP).orElseThrow()) {
                var error = new AtomicReference<Throwable>();
                var thread = Thread.ofVirtual().start(() -> {
                    try {
                        BoundStop.nativeProof(proof);
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                });
                thread.join();
                require(error.get() instanceof WrongThreadException, "stop proof remains confined");
                var copied = proof.info();
                proof.close();
                var read = new AtomicReference<NavigationStop.Info>();
                var reader = Thread.ofVirtual().start(() -> read.set(proof.info()));
                reader.join();
                require(read.get().equals(copied),
                        "immutable facts have no native lifetime/thread dependency");
            }
        }
    }
    private static void resources() throws Exception {
        try (var f = new Fixture(1)) {
            f.begin();
            try (var held = f.owner.engagement(CAPTURE).orElseThrow()) {
                long bytes = held.info().nativeBytes();
                require(bytes > 0 && held.info().wireBytes() == 0, "real fixed native size");
                refusal(Status.MEMORY_LIMIT,
                        () -> f.owner.engagement(new MovementEngagement.Limits(bytes - 1, BYTES)));
                try (
                    var exact =
                        f.owner.engagement(new MovementEngagement.Limits(bytes, 0)).orElseThrow()) {
                    require(exact.info().equals(held.info()), "exact cap preserves actual facts");
                }
            }
            f.stop();
            try (var proof = f.owner.stopped(STOP).orElseThrow()) {
                long bytes = proof.info().nativeBytes();
                refusal(Status.MEMORY_LIMIT,
                        () -> f.owner.stopped(new NavigationStop.Limits(bytes - 1, BYTES)));
                try (var exact =
                         f.owner.stopped(new NavigationStop.Limits(bytes, 0)).orElseThrow()) {
                    require(exact.info().equals(proof.info()), "exact sealed stop cap");
                }
            }
        }
        try (var f = new Hosted(); var held = f.owner.engagement(CAPTURE).orElseThrow()) {
            var used = held.bounds(0, .5, QUERY);
            require(used.status() == Status.READY && used.work() > 0, "measured actual model work");
            require(
                held.bounds(0, .5, new MovementEngagement.QueryLimits(used.work(), 0)).status() ==
                    Status.READY,
                "exact grant and no scratch needed");
            require(held.bounds(0, .5, new MovementEngagement.QueryLimits(used.work() - 1, 0))
                            .status() == Status.WORK_LIMIT,
                    "one short query grant");
            f.callbacks.allocate = true;
            var allocated = held.bounds(0, .5, QUERY);
            require(allocated.status() == Status.READY && allocated.peakBytes() > 0,
                    "actual scratch allocation measured");
            require(held.bounds(0, .5,
                                new MovementEngagement.QueryLimits(allocated.work(),
                                                                   allocated.peakBytes()))
                            .status() == Status.READY,
                    "exact scratch and work caps");
            require(held.bounds(0, .5,
                                new MovementEngagement.QueryLimits(WORK, allocated.peakBytes() - 1))
                            .status() == Status.MEMORY_LIMIT,
                    "one short scratch cap");
            var denied = held.bounds(0, .5, new MovementEngagement.QueryLimits(WORK, 0));
            require(denied.status() == Status.MEMORY_LIMIT && denied.bounds().isEmpty(),
                    "ignored allocation cannot publish bounds");
            f.callbacks.allocate = false;
            f.callbacks.overdraw = true;
            require(held.bounds(0, .5, QUERY).status() == Status.WORK_LIMIT,
                    "ignored overspend stays latched");
            f.callbacks.overdraw = false;
            require(held.bounds(0, .5, QUERY).status() == Status.READY,
                    "new explicit query grant works");
        }
    }
    private static void consumers() throws Exception {
        try (var f = new JniCoordinatedContract.Fixture();
             var held = f.peer.engagement(CAPTURE).orElseThrow()) {
            var original = f.input(0);
            var commitment =
                NativeAvoidance.Commitment.observed(1, held, 0, Optional.empty(), Optional.empty());
            var input = new NativeAvoidance.Coordinated(
                original.population(), original.selfIndex(), original.selfHullCoversPhase(),
                original.velocityPlane(), List.of(commitment), original.permit(),
                original.limits());
            try (var self = JniSteeringExecutionContract.owner(f.build(input))) {
                held.close();
                JniExecutionContract.begin(self, f.self);
                JniExecutionContract.finish(self, f.self);
            }
        }
        try (var stopped = new JniStopRecoveryContract.Stopped("rgn.lpastar");
             var proof = stopped.session.stopped(STOP).orElseThrow();
             var connector =
                 NativeModel
                     .declared(new Revision(4, 1), JniModelOwnersContract.description(false), null,
                               new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
                     .model()
                     .orElseThrow();
             var request = stopped.request()) {
            request.afterStop(proof, stopped.observed,
                              Optional.of(new NativeAgentRequest.StopConnector(connector, 1)));
            proof.close();
            stopped.proof.close();
            connector.close();
            stopped.fixture.close();
            var built = request.openSession(new NativeSession.Revisions(new Revision(22, 1),
                                                                        new Revision(901, 1),
                                                                        new Revision(17, 2)),
                                            new NativeSession.Limits(WORK, BYTES, BYTES));
            try (var session = built.session().orElseThrow()) {
                JniExecutionContract.ready(session);
                require(session.sequence().orElseThrow().initial().equals(stopped.observed.state()),
                        "native recovery from the actual sealed stop");
                require(
                    session
                        .admit(new Revision(501, 1), new NativeSession.MutationLimits(WORK, BYTES))
                        .committed(),
                    "new explicit execution authority");
                JniExecutionContract.finish(session, stopped.driver);
                require(
                    stopped.driver.current.state().position().subtract(new Vec3(2, 0, 0)).length() <
                        1e-6,
                    "actual recovered arrival");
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
        System.out.println("JNI public execution snapshots " + args[1] + " passed");
    }
}
