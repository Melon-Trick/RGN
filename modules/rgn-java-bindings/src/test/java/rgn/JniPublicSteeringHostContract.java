// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.jni.navigation.steering.PhaseWorld;
import rgn.internal.jni.navigation.steering.SteeringConfiguration;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.support.Revision;
import rgn.support.Status;

/** Public host/trajectory and command values, using the real sampled fixture and JNI authority. */
public final class JniPublicSteeringHostContract {
    private static final long BYTES = 1048576, WORK = 100000;
    private static final Revision PERMIT = new Revision(900, 1);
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
    private static final class Host implements SteeringPhase.Host {
        final SteeringPhaseContract.Fixture body;
        long resolveWork = 3, validationWork = 5;
        Status endpoint = Status.READY, validation = Status.READY;
        Revision source;
        SteeringPhase.Coverage coverage = SteeringPhase.Coverage.WHOLE_MOVEMENT;
        RuntimeException error;
        boolean nullEndpoint, nullProof;
        Runnable during;
        int resolves, validations;
        Host(boolean ground) { body = new SteeringPhaseContract.Fixture(ground); }
        @Override
        public SteeringPhase.Endpoint resolve(SteeringPhase.Locomotion input, long available) {
            resolves++;
            require(input.maximumSpeed() == 4 && input.maximumAcceleration() == 10 &&
                        input.maximumAngularSpeed() == 4 &&
                        input.maximumAngularAcceleration() == 10,
                    "all physical/angular settings preserved");
            var result = body.resolve(input, available);
            if (nullEndpoint)
                return null;
            return new SteeringPhase.Endpoint(
                endpoint, endpoint == Status.READY ? result.state() : null, resolveWork);
        }
        @Override
        public SteeringPhase.Proof validate(SteeringPhase.Locomotion input, MovementPhase phase,
                                            SteeringPhase.Trajectory trajectory, long available) {
            validations++;
            var proof = body.validate(input, phase, trajectory, available);
            if (during != null)
                during.run();
            if (error != null)
                throw error;
            if (nullProof)
                return null;
            if (proof.status() != Status.READY)
                return proof;
            return new SteeringPhase.Proof(validation, source == null ? proof.source() : source,
                                           coverage, validationWork);
        }
    }
    private static final class Fixture implements AutoCloseable {
        final Host host;
        final SteeringPhase.Request request;
        final PhaseWorld world;
        final NativeRegistry registry = JniSteeringExecutionContract.registry();
        final NativeModel model;
        final ExecutionDriver driver;
        NativeSteeringExecution owner;
        Fixture(boolean ground) {
            host = new Host(ground);
            var initial = host.body.initial();
            request = host.body.request(
                initial, new Steering.Epoch(new Revision(22, 1), initial.time()), WORK, BYTES);
            world = new PhaseWorld(request.world(), null);
            driver = new ExecutionDriver(initial.body(), initial.source(), initial.state());
            model = (NativeModel)NativeModel
                        .sampled(initial.source(), initial.body(), host.body.model,
                                 new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
                        .model()
                        .orElseThrow();
        }
        SteeringConfiguration configuration() {
            var settings = new NavigationSections.SteeringSettings(
                request.steering(), request.limits().maximumTerms(),
                request.limits().maximumScratchBytes(), request.composition().settings(),
                Optional.empty());
            var physical = request.physical();
            return new SteeringConfiguration(
                request.configuration(),
                new NavigationSections.Checks(physical.checkBytes(), physical.positionError(),
                                              physical.velocityError()),
                new NavigationSections.Execution(physical.positionError(), physical.velocityError(),
                                                 physical.timeError(), physical.maximumStep(),
                                                 physical.samplingBytes()),
                settings, Optional.empty(), Optional.empty());
        }
        NativeSteeringExecution.Build build(long work, SteeringPhase.Boundary boundary) {
            try (var attempt = world.attempt(host, boundary)) {
                return NativeSteeringExecution.createLocal(
                    configuration(), registry, model, world,
                    new NativeSteeringExecution.Attempt(
                        driver.current, request.duration(), request.execution(),
                        boundary == null ? Optional.empty() : Optional.of(boundary.permit()),
                        new NativeInputs.Composition(request.composition())),
                    new NativeSteeringExecution.Limits(work, BYTES, BYTES), INPUTS);
            }
        }
        void open() { owner = JniSteeringExecutionContract.owner(build(WORK, null)); }
        MovementExecution.Report apply(MovementExecution.Command command) {
            MovementExecution.References references = null;
            if (command.kind() == CommandKind.ADVANCE) {
                var sampled = ExecutionValues.samples(
                    owner.samplePending(command.sequence(), driver.current.source(),
                                        new NativeExecution.SamplingLimits(WORK, BYTES)));
                require(sampled.status() == Status.READY, "public bounded pending references");
                var actual = sampled.references().orElseThrow();
                var expected = command.end() == 1 ? host.body.middle : host.body.terminal;
                require(actual.begin().position().equals(driver.current.state().position()) &&
                            actual.end().position().equals(expected.position()) &&
                            actual.end().velocity().equals(expected.velocity()) &&
                            actual.end().hostState() == expected.hostState(),
                        "public references preserve the known host tick states");
                // SampledModel reports discrete states, not a continuous force law.
                // This fixture's host independently applies unit acceleration between
                // its two declared ticks; never use the sampled zero acceleration as a force.
                var force = new Vec3(1, 0, 0);
                references = new MovementExecution.References(
                    new MovementExecution.Reference(actual.begin().position(),
                                                    actual.begin().velocity(), force,
                                                    actual.begin().hostState()),
                    new MovementExecution.Reference(actual.end().position(),
                                                    actual.end().velocity(), force,
                                                    actual.end().hostState()));
            }
            var expectedPose =
                command.end() == 1 ? host.body.middle.hostState() : host.body.terminal.hostState();
            var receipt = command.kind() == CommandKind.ADVANCE
                              ? driver.apply(command, references,
                                             state
                                             -> new State(state.position(), state.velocity(),
                                                          state.support(), expectedPose))
                              : driver.apply(command, references);
            return ExecutionValues.report(owner.acknowledge(ExecutionValues.receipt(receipt)));
        }
        void begin() {
            apply(
                ExecutionValues.proposal(owner.propose(driver.current, 1)).command().orElseThrow());
        }
        void finish() {
            for (int step = 0; driver.current.owner().isPresent() && step < 4; ++step)
                apply(ExecutionValues.proposal(owner.propose(driver.current, 1))
                          .command()
                          .orElseThrow());
            require(driver.current.owner().isEmpty() &&
                        ExecutionValues.report(owner.execution()).phase() == Phase.COMPLETED,
                    "applied public receipts finish native phase " + driver.current + " " +
                        ExecutionValues.report(owner.execution()));
        }
        void stop() {
            ExecutionValues.report(owner.requestInterruption());
            var command =
                ExecutionValues.proposal(owner.propose(driver.current, 1)).command().orElseThrow();
            require(command.kind() == CommandKind.INTERRUPT, "explicit interruption command");
            var report = apply(command);
            require(report.phase() == Phase.INTERRUPTED && report.authority() == Authority.FREE,
                    "confirmed host stop");
        }
        @Override
        public void close() {
            if (owner != null) {
                if (driver.current.owner().isPresent())
                    stop();
                owner.close();
            }
            model.close();
            registry.close();
        }
    }
    private static void composition() {
        for (boolean ground : new boolean[] {true, false}) {
            try (var f = new Fixture(ground)) {
                f.host.body.checkBorrowThread = true;
                var initial = f.driver.current;
                f.open();
                require(f.driver.current.equals(initial) && f.host.resolves == 1 &&
                            f.host.validations == 1,
                        "public callbacks prepare without effects");
                var nativeProposal = f.owner.propose(initial, 1);
                var proposal = ExecutionValues.proposal(nativeProposal);
                require(proposal.report().pendingSequence() ==
                                proposal.command().orElseThrow().sequence() &&
                            proposal.command().orElseThrow().phase().contact() ==
                                f.host.body.model.contact(),
                        "public command flags/contact/pending retained");
                f.apply(proposal.command().orElseThrow());
                f.finish();
                require(f.driver.current.state().equals(f.host.body.terminal) &&
                            f.driver.current.time() == 2 && f.host.validations == 1,
                        "actual sampled poses/support preserved without reusing host callback");
                require(ExecutionValues.report(f.owner.execution())
                            .arrival()
                            .orElseThrow()
                            .equals(f.driver.current),
                        "native confirmed arrival copied");
            }
        }
    }
    private static void contracts() {
        for (int kind = 0; kind < 5; ++kind) {
            try (var f = new Fixture(false)) {
                if (kind == 0)
                    f.host.endpoint = Status.COLLISION;
                if (kind == 1)
                    f.host.coverage = SteeringPhase.Coverage.ENDPOINTS;
                if (kind == 2)
                    f.host.source = new Revision(f.request.world().source().identity(), 2);
                if (kind == 3)
                    f.host.nullEndpoint = true;
                if (kind == 4)
                    f.host.nullProof = true;
                var result = f.build(WORK, null);
                var expected = kind == 0   ? Status.REFUSED
                               : kind == 1 ? Status.UNSUPPORTED
                               : kind == 2 ? Status.STALE
                                           : Status.CALLBACK_FAILURE;
                require(result.report().status() == expected && result.execution().isEmpty() &&
                            f.driver.effects == 0,
                        "public proof/refusal/null semantics " + kind + " " + result.report());
                if (kind == 0)
                    require(result.report().preparation().orElseThrow().refusal() ==
                                MovementRefusal.COLLISION,
                            "collision reason preserved");
            }
        }
        try (var f = new Fixture(true)) {
            f.host.during = ()
                -> require(f.host.body.borrow.bounds(-1, 2).status() == Status.INVALID,
                           "invalid query refused");
            var result = f.build(WORK, null);
            require(result.report().status() == Status.INVALID && result.execution().isEmpty(),
                    "ignored trajectory error cannot certify whole sweep");
        }
        var ordinary = JniSteeringExecutionContract.driver(false).current;
        for (var status : Status.values()) {
            var receipt = new MovementExecution.Receipt(new Revision(1, 1), 1, Disposition.UNKNOWN,
                                                        Issue.NONE, status, Optional.of(ordinary));
            boolean represented = switch (status) {
                case READY, REFUSED, UNSUPPORTED, INVALID, STALE, WORK_LIMIT, MEMORY_LIMIT,
                    ALLOCATION_FAILURE, CALLBACK_FAILURE, NUMERIC_RANGE, MISSING_DATA ->
                    true;
                default -> false;
            };
            if (represented)
                require(ExecutionValues.receipt(receipt).detail() ==
                            MovementValues.callback(status),
                        "closed receipt diagnostic preserved");
            else
                expect(ExecutionException.class, () -> ExecutionValues.receipt(receipt));
        }
        for (var status : MovementStatus.values())
            require(MovementValues.status(status) != null, "complete aggregate movement mapping");
        require(MovementValues.status(MovementStatus.INVALID_SETTINGS) == Status.INVALID &&
                    MovementValues.status(MovementStatus.PHASE_LIMIT) == Status.MEMORY_LIMIT &&
                    MovementValues.status(MovementStatus.UNAVAILABLE) == Status.NATIVE_FAILURE,
                "distinct non-equivalent aggregate mappings");
        expect(ExecutionException.class,
               ()
                   -> ExecutionValues.report(new NativeExecution.Result(
                       Optional.empty(), Optional.empty(), Optional.empty())));
    }
    private static void ownership() throws Exception {
        try (var f = new Fixture(true)) {
            var leaked = new AtomicReference<PhaseWorld.Attempt>();
            f.host.during = () -> {
                require(f.world.publish(new Revision(21, 2), new Revision(22, 1)) ==
                            Status.REENTRANT,
                        "world cannot mutate in callback");
                expect(ExecutionException.class, () -> f.world.attempt(f.host, null));
                expect(ExecutionException.class, () -> leaked.get().close());
            };
            NativeSteeringExecution.Build build;
            try (var attempt = f.world.attempt(f.host, null)) {
                leaked.set(attempt);
                var error = new AtomicReference<Throwable>();
                var thread = new Thread(() -> {
                    try {
                        attempt.close();
                    } catch (WrongThreadException expected) {
                        return;
                    } catch (Throwable failure) {
                        error.set(failure);
                        return;
                    }
                    error.set(new AssertionError("foreign close allowed"));
                });
                thread.start();
                thread.join();
                require(error.get() == null, "attempt thread confinement");
                build = NativeSteeringExecution.createLocal(
                    f.configuration(), f.registry, f.model, f.world,
                    new NativeSteeringExecution.Attempt(
                        f.driver.current, 2, f.request.execution(), Optional.empty(),
                        new NativeInputs.Composition(f.request.composition())),
                    new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS);
            }
            f.owner = JniSteeringExecutionContract.owner(build);
            leaked.get().close();
            expect(IllegalStateException.class, () -> f.host.body.borrow.sample(1));
            expect(IllegalStateException.class, () -> f.host.body.borrow.bounds(0, 2));
            f.begin();
            f.finish();
        }
        try (var f = new Fixture(false)) {
            var cause = new IllegalStateException("public host failure");
            f.host.error = cause;
            var failed = f.build(WORK, null);
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.report().failure().orElseThrow() == cause,
                    "actual host cause preserved");
            f.host.error = null;
            f.open();
            f.begin();
            f.finish();
            require(failed.report().failure().orElseThrow() == cause,
                    "historical cause survives later operation");
        }
    }
    private static void resources() {
        long used;
        try (var f = new Fixture(false)) {
            var result = f.build(WORK, null);
            f.owner = JniSteeringExecutionContract.owner(result);
            used = result.report().totalWork();
        }
        for (boolean exact : new boolean[] {true, false}) {
            try (var f = new Fixture(false)) {
                var result = f.build(used - (exact ? 0 : 1), null);
                require(result.report().totalWork() <= used - (exact ? 0 : 1) &&
                            f.driver.effects == 0,
                        "host + native trajectory queries share original grant");
                if (exact) {
                    f.owner = JniSteeringExecutionContract.owner(result);
                    require(result.report().totalWork() == used, "exact callback budget");
                } else
                    require(result.report().status() == Status.WORK_LIMIT &&
                                result.execution().isEmpty(),
                            "one credit short refuses without Java exception " + result.report());
            }
        }
        for (long bad : new long[] {-1, Long.MAX_VALUE}) {
            try (var f = new Fixture(true)) {
                f.host.resolveWork = bad;
                var result = f.build(WORK, null);
                require(result.report().status() == Status.WORK_LIMIT &&
                            result.execution().isEmpty() && f.host.validations == 0,
                        "invalid host debit refuses before trajectory");
            }
            try (var f = new Fixture(true)) {
                f.host.validationWork = bad;
                var result = f.build(WORK, null);
                require(result.report().status() == Status.WORK_LIMIT &&
                            result.execution().isEmpty(),
                        "invalid validation debit cannot publish proof");
            }
        }
        try (var f = new Fixture(false)) {
            var result = f.build(0, null);
            require(result.report().status() == Status.WORK_LIMIT && f.host.resolves == 0,
                    "zero grant before host effects");
        }
    }
    private static void consumers() {
        try (var f = new Fixture(false)) {
            f.open();
            var source = f.request.world().source();
            var frame = f.request.world().frame();
            require(f.world.publish(source, frame) == Status.INVALID &&
                        f.world.publish(new Revision(source.identity() + 1, 2), frame) ==
                            Status.INVALID,
                    "publication rejects same version or changed identity");
            require(f.world.publish(new Revision(source.identity(), 2), frame) == Status.READY,
                    "explicit newer publication");
            var stale = ExecutionValues.proposal(f.owner.propose(f.driver.current, 1));
            require(stale.command().isEmpty() && stale.report().movement() == Status.STALE &&
                        f.driver.effects == 0,
                    "new physical revision invalidates unstarted phase");
        }
        var unsigned =
            new PhaseWorld(new SteeringPhase.World(new Revision(1, Long.MAX_VALUE),
                                                   new Revision(2, 1), new Vec3(0, 0, 0)),
                           null);
        require(unsigned.publish(new Revision(1, Long.MIN_VALUE), new Revision(2, 2)) ==
                        Status.READY &&
                    unsigned.metadata().source().revision() == Long.MIN_VALUE,
                "unsigned publication crosses sign bit");
        try (var f = new Fixture(true)) {
            var saved = new AtomicReference<SteeringPhase.Trajectory>();
            var boundary =
                new SteeringPhase.Boundary(PERMIT, (permit, input, phase, path, available) -> {
                    var braking = new ExecutionDriver.Braking(f.host.body.terminal);
                    require(permit.equals(PERMIT) &&
                                path.sample(phase.duration()).value().orElseThrow().hostState() ==
                                    f.host.body.terminal.hostState() &&
                                braking.bounds(0, braking.duration()).maximum().x() < 3,
                            "real public endpoint, permit and fixture braking fallback");
                    saved.set(path);
                    return new SteeringPhase.BoundaryProof(Status.READY, 2);
                });
            f.owner = JniSteeringExecutionContract.owner(f.build(WORK, boundary));
            expect(IllegalStateException.class, () -> saved.get().sample(2));
            var proposal = ExecutionValues.proposal(f.owner.propose(f.driver.current, 1));
            var command = proposal.command().orElseThrow();
            require(command.steeringBoundary().orElseThrow().equals(PERMIT) &&
                        !command.releasesAtPhaseEnd(),
                    "public command carries actual retained boundary");
            var unknown = new MovementExecution.Receipt(
                command.execution(), command.sequence(), Disposition.UNKNOWN, Issue.NONE,
                Status.READY, Optional.empty(), command.regionalRevision(),
                command.regionalContinuation(), command.coordination(), command.steeringBoundary());
            var unresolved =
                ExecutionValues.report(f.owner.acknowledge(ExecutionValues.receipt(unknown)));
            require(unresolved.authority() == Authority.UNKNOWN &&
                        ExecutionValues.proposal(f.owner.propose(f.driver.current, 1))
                            .command()
                            .isEmpty() &&
                        f.driver.effects == 0,
                    "unknown public receipt never replays an effect");
            expect(IllegalStateException.class, f.owner::close);
            f.apply(command);
            for (int i = 0; f.owner.frontier().isEmpty() && i < 4; ++i)
                f.apply(ExecutionValues.proposal(f.owner.propose(f.driver.current, 1))
                            .command()
                            .orElseThrow());
            require(f.owner.frontier().orElseThrow().equals(f.driver.current) &&
                        f.driver.current.owner().isPresent(),
                    "frontier is confirmed and authority retained");
            f.stop();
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
        System.out.println("JNI public steering host " + args[1] + " passed");
    }
}
