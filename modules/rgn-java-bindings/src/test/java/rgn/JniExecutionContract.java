// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.NativeEngagement;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.execution.NativeStop;
import rgn.internal.jni.navigation.search.NativeChanges;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.Contact;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.execution.NavigationRecovery;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** The host applies commands, not planner samples-as-receipts. All kernels remain native. */
public final class JniExecutionContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2),
                                  EXECUTION = new Revision(Long.MIN_VALUE + 500, 1);
    private static final NativeSession.MutationLimits ADMISSION =
        new NativeSession.MutationLimits(WORK, BYTES);
    private static final NativeExecution.SamplingLimits SAMPLING =
        new NativeExecution.SamplingLimits(64, BYTES);
    private static final NativeEngagement.Limits BOUNDS = new NativeEngagement.Limits(64, BYTES);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static void require(boolean value, String detail) {
        if (!value)
            throw new AssertionError(detail);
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
    static NativeExecution.Snapshot snapshot(NativeExecution.Result result) {
        require(result.failure().isEmpty(), "unexpected host failure " + result.failure());
        return result.execution().orElseThrow();
    }
    static NativeExecution.Command command(NativeExecution.Result result) {
        snapshot(result);
        return result.command().orElseThrow();
    }
    static void ready(NativeSession session) {
        require(JniSessionContract.finish(session).status() == Status.READY,
                "ready native planning");
    }
    static void admit(NativeSession session) {
        var result = session.admit(EXECUTION, ADMISSION);
        require(result.status() == Status.READY && result.committed() &&
                    result.failure().isEmpty() &&
                    result.execution().orElseThrow().phase() == Phase.READY,
                "native admission " + result);
    }
    private static MovementExecution.Command toHost(NativeExecution.Command value) {
        return new MovementExecution.Command(
            value.execution(), value.sequence(), value.kind(), value.before(),
            value.candidate().phase(), value.begin(), value.end(), value.phaseFinal(),
            value.releasesAtPhaseEnd(), value.regionalRevision(), value.regionalContinuation(),
            value.coordination(), value.steeringBoundary());
    }
    private static NativeExecution.Receipt receipt(MovementExecution.Receipt value) {
        require(value.movement() == Status.READY || value.movement() == Status.STALE,
                "fixture receipt status");
        return new NativeExecution.Receipt(
            value.execution(), value.sequence(), value.disposition(), value.issue(),
            value.movement() == Status.READY ? MovementStatus.READY : MovementStatus.STALE,
            MovementRefusal.NONE, value.observation(), value.regionalRevision(),
            value.regionalContinuation(), value.coordination(), value.steeringBoundary());
    }
    private static NativeExecution.Receipt outcome(NativeExecution.Command command,
                                                   Disposition disposition, Issue issue,
                                                   MovementStatus detail, MovementRefusal refusal,
                                                   Optional<Observation> observation) {
        return new NativeExecution.Receipt(
            command.execution(), command.sequence(), disposition, issue, detail, refusal,
            observation, command.regionalRevision(), command.regionalContinuation(),
            command.coordination(), command.steeringBoundary());
    }
    static NativeExecution.Receipt apply(NativeExecution.Owner session, ExecutionDriver driver,
                                         NativeExecution.Command command) {
        MovementExecution.References references = null;
        if (command.kind() == CommandKind.ADVANCE) {
            var samples =
                session.samplePending(command.sequence(), driver.current.source(), SAMPLING);
            require(samples.status() == Status.READY && samples.work() > 0 &&
                        samples.work() <= SAMPLING.work(),
                    "native bounded pending samples " + samples);
            var a = samples.begin().orElseThrow();
            var b = samples.end().orElseThrow();
            references = new MovementExecution.References(
                new MovementExecution.Reference(a.state().position(), a.state().velocity(),
                                                a.acceleration(), a.state().hostState()),
                new MovementExecution.Reference(b.state().position(), b.state().velocity(),
                                                b.acceleration(), b.state().hostState()));
        }
        return receipt(driver.apply(toHost(command), references));
    }
    static NativeExecution.Snapshot begin(NativeExecution.Owner session, ExecutionDriver driver) {
        var command = command(session.propose(driver.current, .25));
        require(command.kind() == CommandKind.BEGIN, "begin command");
        return snapshot(session.acknowledge(apply(session, driver, command)));
    }
    static NativeExecution.Snapshot finish(NativeExecution.Owner session, ExecutionDriver driver) {
        var state = snapshot(session.execution());
        for (int step = 0; state.phase() != Phase.COMPLETED && step < 128; step++) {
            var proposal = session.propose(driver.current, .25);
            var command = command(proposal);
            require(command.kind() != CommandKind.INTERRUPT, "unexpected interruption " + proposal);
            state = snapshot(session.acknowledge(apply(session, driver, command)));
        }
        require(state.phase() == Phase.COMPLETED && state.authority() == Authority.FREE &&
                    state.arrival().orElseThrow().equals(driver.current),
                "completion requires final applied receipt " + state);
        return state;
    }
    static NativeExecution.Snapshot stop(NativeExecution.Owner session, ExecutionDriver driver) {
        session.requestInterruption();
        var pending = session.pending().command();
        var command = pending.isPresent() ? pending.orElseThrow()
                                          : command(session.propose(driver.current, .25));
        require(command.kind() == CommandKind.INTERRUPT, "resolve prior command before stop");
        var report = snapshot(session.acknowledge(apply(session, driver, command)));
        require(report.phase() == Phase.INTERRUPTED && report.authority() == Authority.FREE &&
                    report.arrival().isEmpty(),
                "applied stop " + report);
        return report;
    }
    private static void composition() {
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            require(session.execution().execution().isEmpty() &&
                        session
                            .propose(
                                new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0))
                                    .current,
                                .25)
                            .execution()
                            .isEmpty(),
                    "no fake execution before admission");
            ready(session);
            var bad = session.admit(new Revision(0, 1), ADMISSION);
            require(!bad.committed() && bad.status() == Status.INVALID,
                    "reserved execution identity refused without moving sequence");
            admit(session);
            fixture.request.close();
            fixture.profile.close();
            fixture.context.close();
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            require(driver.effects == 0, "admission has no host effect");
            var proposed = session.propose(driver.current, .25);
            var command = command(proposed);
            require(driver.effects == 0 && snapshot(proposed).authority() == Authority.UNKNOWN &&
                        command.candidate().source().equals(WORLD) &&
                        command.candidate().body() == BODY,
                    "copied command is not an applied receipt");
            expect(IllegalStateException.class, session::close);
            var repeated = session.propose(driver.current, .25);
            require(repeated.command().isEmpty() &&
                        snapshot(repeated).event() == Event.AWAITING_RECEIPT &&
                        session.pending().command().orElseThrow().equals(command),
                    "no implicit replay");
            var accepted = apply(session, driver, command);
            require(snapshot(session.acknowledge(accepted)).event() == Event.BEGAN &&
                        driver.effects == 1,
                    "real begin receipt");
            require(snapshot(session.acknowledge(accepted)).event() == Event.IGNORED &&
                        driver.effects == 1,
                    "duplicate receipt no new effect");
            var blocked = session.admit(new Revision(501, 1), ADMISSION);
            require(!blocked.committed() && blocked.status() == Status.AUTHORITY_UNRESOLVED,
                    "existing owner cannot be replaced");
            var report = finish(session, driver);
            require(report.movementIndex() == 1 && driver.current.state().position().x() == 2,
                    "two native phases, one authority");
            require(session.stopped(BYTES).status() == Status.ABSENT &&
                        session.engagement(BYTES).status() == Status.ABSENT,
                    "arrival is not an interruption/active engagement");
        }
    }
    private static void contracts() {
        // A Java implementation of the interface never manufactures a typed native peer.
        NativeExecution.Owner foreign = new NativeExecution.Owner() {
            @Override
            public void close() {}
        };
        var observed = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0)).current;
        var receipt = new NativeExecution.Receipt(
            EXECUTION, 1, Disposition.UNKNOWN, Issue.NONE, MovementStatus.READY,
            MovementRefusal.NONE, Optional.empty(), Optional.empty(), Optional.empty(),
            Optional.empty(), Optional.empty());
        for (Runnable operation :
             List.<Runnable>of(foreign::execution, foreign::pending,
                               ()
                                   -> foreign.propose(observed, .25),
                               ()
                                   -> foreign.acknowledge(receipt),
                               foreign::requestInterruption,
                               ()
                                   -> foreign.samplePending(1, WORLD, SAMPLING),
                               ()
                                   -> foreign.engagement(BYTES),
                               ()
                                   -> foreign.stopped(BYTES),
                               foreign::maximumSamplingBytes, foreign::regionalResidentBytes,
                               foreign::regionalFrontier, foreign::regionalStop,
                               () -> foreign.proposeRegionalContinuation(observed, EXECUTION)))
            expect(IllegalArgumentException.class, operation);
        recovery();
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            ready(session);
            admit(session);
            require(session.maximumSamplingBytes() == BYTES && session.regionalStop().isEmpty(),
                    "session exposes its actual sampling cap without inventing a regional goal");
            JniRegionalPlanContract.rejectSessionStage(session);
            for (Runnable operation : List.<Runnable>of(
                     session::regionalResidentBytes, session::regionalFrontier,
                     () -> session.proposeRegionalContinuation(observed, EXECUTION))) {
                try {
                    operation.run();
                    throw new AssertionError("Session has no transferable regional window");
                } catch (MovementExecution.ExecutionException failure) {
                    require(failure.status() == Status.INVALID && failure.getCause() == null,
                            "native session role refusal");
                }
            }
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            var begin = command(session.propose(driver.current, .25));
            var unknown = outcome(begin, Disposition.UNKNOWN, Issue.NONE, MovementStatus.READY,
                                  MovementRefusal.NONE, Optional.empty());
            require(snapshot(session.acknowledge(unknown)).issue() == Issue.OUTCOME_UNKNOWN &&
                        driver.effects == 0,
                    "unknown does not prove no effects");
            var wrong = new NativeExecution.Receipt(
                begin.execution(), begin.sequence() + 1, Disposition.APPLIED, Issue.NONE,
                MovementStatus.READY, MovementRefusal.NONE, Optional.of(driver.current),
                Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty());
            require(snapshot(session.acknowledge(wrong)).event() == Event.IGNORED,
                    "wrong receipt sequence ignored");
            expect(IllegalStateException.class, session::close);
            var actual = apply(session, driver, begin);
            var forgedPermit = new NativeExecution.Receipt(
                actual.execution(), actual.sequence(), actual.disposition(), actual.issue(),
                actual.detail(), actual.refusal(), actual.observation(), actual.regionalRevision(),
                actual.regionalContinuation(), Optional.of(new Revision(123, 1)),
                actual.steeringBoundary());
            require(snapshot(session.acknowledge(forgedPermit)).event() == Event.AWAITING_RECEIPT &&
                        session.pending().command().orElseThrow().sequence() == begin.sequence(),
                    "unverified permit echo refused, command retained");
            expect(ClassCastException.class, () -> session.acknowledge(polluted(actual)));
            require(snapshot(session.acknowledge(actual)).authority() == Authority.OWNED &&
                        driver.effects == 1,
                    "reconciliation uses one actual effect");
            require(session.stopped(BYTES).status() == Status.ABSENT, "not stopped while active");
            stop(session, driver);
        }
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            ready(session);
            admit(session);
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            var begin = command(session.propose(driver.current, .25));
            var refused = session.acknowledge(
                outcome(begin, Disposition.DECLINED, Issue.MOVEMENT_FAILURE, MovementStatus.REFUSED,
                        MovementRefusal.COLLISION, Optional.of(driver.current)));
            var report = snapshot(refused);
            require(report.phase() == Phase.FAILED && report.authority() == Authority.FREE &&
                        report.detail() == MovementStatus.REFUSED &&
                        report.refusal() == MovementRefusal.COLLISION && driver.effects == 0,
                    "exact native refusal kept, no invented applied effect");
        }
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            ready(session);
            admit(session);
            var report = snapshot(session.requestInterruption());
            require(report.phase() == Phase.INTERRUPTED && report.authority() == Authority.FREE &&
                        session.stopped(BYTES).status() == Status.ABSENT,
                    "unstarted cancellation is not physical stop proof");
        }
    }
    private static NativeProfile withRecovery(NativeProfile profile) {
        var none = NativeProfile.Overrides.none();
        var recovery =
            new NavigationRecovery(Optional.empty(), NavigationRecovery.Continuation.REPLAN,
                                   NavigationRecovery.Continuation.WAIT_FOR_OBSERVATION, false);
        var values = new NativeProfile.Overrides(
            none.strategy(), none.search(), none.checks(), none.sequence(),
            Optional.of(new Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.of(recovery))),
            none.maximumPathBytes(), none.incremental(), none.steering(), none.smoothing(),
            none.following(), none.steeringAvoidance(), none.steeringChoice(), none.domains());
        var result = profile.request(
            new NativeProfile.Request(
                values, new Revision(18, 1),
                Optional.of(new NativeProfile.RepairRequest(new Revision(19, 1), Optional.empty())),
                Optional.empty(), false),
            new NativeProfile.RequestLimits(
                WORK, BYTES, new NativeProfile.ConversionLimits(BYTES, 4096, 16, 16),
                new NativeProfile.ResolutionLimits(4096, 16, 4096, 16, BYTES, 16, BYTES)));
        require(result.profile().isPresent(), "recovery profile " + result.report());
        return result.profile().orElseThrow();
    }
    private static void recovery() {
        for (boolean stale : List.of(false, true)) {
            try (var fixture = new JniSessionContract.Fixture("rgn.lpastar");
                 var profile = withRecovery(fixture.profile)) {
                fixture.request.usingProfile(profile);
                var session = fixture.open();
                ready(session);
                admit(session);
                var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
                begin(session, driver);
                if (stale) {
                    fixture.live.revision = new Revision(7, 3);
                    driver.revise();
                } else
                    driver.current = new Observation(
                        BODY, WORLD, driver.current.version() + 1, driver.current.time(),
                        new State(new Vec3(.75, 0, 0), VELOCITY, OptionalLong.empty(), 8),
                        driver.current.owner());
                var failed = snapshot(session.propose(driver.current, .25));
                var expected = stale ? NavigationRecovery.Action.WAIT_FOR_OBSERVATION
                                     : NavigationRecovery.Action.STOP_THEN_REPLAN;
                require(failed.recovery().orElseThrow().action() == expected &&
                            !failed.recovery().orElseThrow().stopObserved(),
                        "native recovery intent is not stop evidence " + failed);
                var stopped = stop(session, driver);
                require(stopped.recovery().orElseThrow().action() == expected &&
                            stopped.recovery().orElseThrow().stopObserved(),
                        "native recovery stop confirmed only by receipt");
            }
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static NativeExecution.Receipt polluted(NativeExecution.Receipt value) {
        return new NativeExecution.Receipt(
            value.execution(), value.sequence(), value.disposition(), value.issue(), value.detail(),
            value.refusal(), (Optional)Optional.of("not an observation"), value.regionalRevision(),
            value.regionalContinuation(), value.coordination(), value.steeringBoundary());
    }
    private static void ownership() throws InterruptedException {
        NativeEngagement retained;
        NativeStop proof;
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            ready(session);
            admit(session);
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            fixture.live.metadataCallback =
                () -> expect(IllegalStateException.class, session::close);
            begin(session, driver);
            fixture.live.metadataCallback = null;
            retained = session.engagement(BYTES).engagement().orElseThrow();
            require(retained.inspect().observation().equals(driver.current) &&
                        retained.inspect().receiptSequence() == 1,
                    "actual receipt-backed engagement");
            var pendingSample = command(session.propose(driver.current, .25));
            fixture.live.metadataCallback = () -> {
                expect(IllegalStateException.class, session::close);
                expect(IllegalStateException.class, session::execution);
                expect(IllegalStateException.class, session::checkOpen);
            };
            require(session.samplePending(pendingSample.sequence(), WORLD, SAMPLING).status() ==
                        Status.READY,
                    "sampling keeps owner-call exclusion without a second Java loan");
            fixture.live.metadataCallback = null;
            snapshot(session.acknowledge(apply(session, driver, pendingSample)));
            var wrongThread = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        retained.inspect();
                    } catch (Throwable error) {
                        wrongThread.set(error);
                    }
                })
                .join();
            require(wrongThread.get() instanceof WrongThreadException,
                    "engagement Java owner Thread");
            var first = new IllegalStateException("execution world metadata");
            fixture.live.metadataError = first;
            var failed = session.propose(driver.current, .25);
            require(failed.failure().orElseThrow() == first, "first callback cause retained");
            fixture.live.metadataError = null;
            stop(session, driver);
            proof = session.stopped(BYTES).stop().orElseThrow();
            require(proof.inspect().observation().equals(driver.current) &&
                        proof.inspect().execution().equals(EXECUTION),
                    "native sealed stop");
            session.close();
            require(failed.failure().orElseThrow() == first, "copied failure survives close");
        }
        try (retained; proof) {
            require(retained.bounds(0, retained.inspect().remaining(), BOUNDS).status() ==
                        Status.READY,
                    "captured model survives session/inputs without execution grant");
            require(proof.inspect().observation().owner().isEmpty(),
                    "sealed facts survive owner retirement");
        }
        expect(IllegalStateException.class, retained::inspect);
        expect(IllegalStateException.class, proof::inspect);
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
                    var session = fixture.open();
                    ready(session);
                    admit(session);
                    finish(session,
                           new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0)));
                } catch (Throwable error) {
                    virtualFailure.set(error);
                }
            })
            .join();
        require(virtualFailure.get() == null,
                "virtual-thread authority/callback journey " + virtualFailure.get());
    }
    private static void resources() {
        require(NativeSession.Controls.class.getRecordComponents().length == 3,
                "existing JNI2 Controls binary shape remains unchanged");
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            ready(session);
            long bytes = NativeSession.controls().admissionBytes();
            var refused =
                session.admit(EXECUTION, new NativeSession.MutationLimits(WORK, bytes - 1));
            require(refused.status() == Status.MEMORY_LIMIT && !refused.committed() &&
                        session.execution().execution().isEmpty(),
                    "admission control preflight");
            var accepted = session.admit(EXECUTION, new NativeSession.MutationLimits(WORK, bytes));
            require(accepted.committed(), "exact grant control cap");
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            begin(session, driver);
            var capture = session.engagement(0);
            require(capture.status() == Status.MEMORY_LIMIT && capture.engagement().isEmpty(),
                    "bounded engagement capture");
            try (var exact = session.engagement(capture.handleBytes()).engagement().orElseThrow()) {
                require(exact.bounds(0, .5, new NativeEngagement.Limits(0, BYTES)).status() ==
                                Status.WORK_LIMIT &&
                            exact.bounds(-1, .5, BOUNDS).status() == Status.INVALID,
                        "bounded/ranged native bounds");
            }
            var advance = command(session.propose(driver.current, .25));
            long before = snapshot(session.execution()).work();
            var shortGrant = session.samplePending(advance.sequence(), WORLD,
                                                   new NativeExecution.SamplingLimits(0, BYTES));
            require(shortGrant.status() == Status.WORK_LIMIT && shortGrant.begin().isEmpty() &&
                        shortGrant.end().isEmpty() &&
                        snapshot(session.execution()).work() == before,
                    "sampling grant separate from execution");
            require(session.samplePending(advance.sequence() + 1, WORLD, SAMPLING).status() ==
                            Status.ABSENT &&
                        session.samplePending(advance.sequence(), new Revision(7, 99), SAMPLING)
                                .status() == Status.STALE,
                    "pending identity and source checked");
            snapshot(session.acknowledge(apply(session, driver, advance)));
            stop(session, driver);
            var small = session.stopped(0);
            require(small.status() == Status.MEMORY_LIMIT && small.stop().isEmpty(),
                    "bounded sealed stop capture");
            try (var exact = session.stopped(small.handleBytes()).stop().orElseThrow()) {
                require(exact.inspect().handleBytes() == small.handleBytes(), "exact stop control");
            }
        }
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            ready(session);
            var admitted = session.admit(EXECUTION, new NativeSession.MutationLimits(0, BYTES));
            require(admitted.committed(), "lazy zero execution grant");
            var report = snapshot(session.propose(
                new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0)).current, .25));
            require(report.phase() == Phase.FAILED &&
                        report.detail() == MovementStatus.WORK_LIMIT &&
                        report.authority() == Authority.FREE,
                    "no planning credits silently fund execution " + report);
        }
        hostedBounds();
    }
    private static final class Hosted implements HostMovementModel.Callbacks {
        boolean allocate, overdraw;
        RuntimeException error;
        QueryContext borrowed;
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext context) {
            context.consume(1);
            return new HostMovementModel.Result<>(
                Status.READY, new HostMovementModel.Program(
                                  ZERO, ZERO, 5, 3, Contact.ENDPOINT_SUPPORT, Long.MIN_VALUE + 71));
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double elapsed, QueryContext context) {
            context.consume(1);
            var initial = candidate.phase().initial();
            return new HostMovementModel.Result<>(
                Status.READY,
                new MovementModel.Sample(new State(new Vec3(initial.position().x() + elapsed, 0, 0),
                                                   VELOCITY, OptionalLong.empty(), 8),
                                         ZERO, false));
        }
        @Override
        public HostMovementModel.Result<Bounds>
        bounds(MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
            borrowed = context;
            context.consume(1);
            if (error != null)
                throw error;
            if (overdraw)
                context.consume(context.remainingWork() + 1);
            if (allocate) {
                try {
                    context.allocate(32, 8);
                } catch (IllegalStateException ignored) {
                }
            }
            double x = candidate.phase().initial().position().x();
            return new HostMovementModel.Result<>(
                Status.READY, new Bounds(new Vec3(x + begin, 0, 0), new Vec3(x + end, 0, 0)));
        }
    }
    private static void hostedBounds() {
        var callback = new Hosted();
        var source = new JniSessionContract.Host();
        source.model = 0;
        NativeEngagement retained;
        try (var model = NativeModel.hosted(new Revision(4, 1), true, BYTES, callback,
                                            HostMovementModel.Capabilities.NONE);
             var models =
                 NativeCatalogue
                     .create(
                         new Revision(90, 1),
                         List.of(new MovementCatalogue.Entry(
                             "host.motion", new MovementCatalogue.Hosted(new Revision(4, 1), model),
                             new MovementCatalogue.Generation(100, List.of(1.0)))),
                         new NativeCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow();
             var context =
                 NativeContext
                     .source(new NativeContext.SourceSetup(
                                 source, models, 0, -1,
                                 new NativeContext.SourceLimits(BYTES, BYTES, BYTES)),
                             registries,
                             new NativeContext.Limits(16, 16, 16, BYTES, BYTES, WORK, BYTES))
                     .context()
                     .orElseThrow();
             var profile = JniMovementSourceContract.repairProfile("rgn.lpastar");
             var request = context.agent(BODY, BYTES)
                               .request()
                               .orElseThrow()
                               .usingProfile(profile)
                               .in(new JniSessionContract.World())
                               .planning(new JniSessionContract.World())
                               .from(JniMovementSourceContract.state(0))
                               .goal(JniMovementSourceContract.state(2));
             var session = request
                               .openSession(new NativeSession.Revisions(new Revision(22, 1),
                                                                        new Revision(900, 1),
                                                                        new Revision(17, 1)),
                                            new NativeSession.Limits(WORK, BYTES, BYTES))
                               .session()
                               .orElseThrow()) {
            ready(session);
            admit(session);
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            var first = command(session.propose(driver.current, .25));
            require(first.candidate().phase().extension() == Long.MIN_VALUE + 71 &&
                        first.candidate().priority() == 3,
                    "opaque program/priority copied without C transport");
            snapshot(session.acknowledge(apply(session, driver, first)));
            retained = session.engagement(BYTES).engagement().orElseThrow();
            try (var captured = session.engagement(BYTES).engagement().orElseThrow()) {
                callback.allocate = true;
                var memory = captured.bounds(0, .5, new NativeEngagement.Limits(64, 0));
                require(memory.status() == Status.MEMORY_LIMIT && memory.failure().isEmpty() &&
                            memory.bounds().isEmpty(),
                        "ignored native scratch refusal preserved " + memory);
                callback.allocate = false;
                callback.overdraw = true;
                require(captured.bounds(0, .5, BOUNDS).status() == Status.WORK_LIMIT,
                        "ignored work refusal preserved");
                callback.overdraw = false;
                callback.error = new IllegalStateException("retained model bounds");
                var failed = captured.bounds(0, .5, BOUNDS);
                require(failed.failure().orElseThrow() == callback.error &&
                            failed.status() == Status.CALLBACK_FAILURE,
                        "original model cause");
                callback.error = null;
                require(captured.bounds(0, .5, BOUNDS).status() == Status.READY,
                        "fresh independent bounded read");
                expect(IllegalStateException.class, () -> callback.borrowed.remainingWork());
            }
            stop(session, driver);
        }
        try (retained) {
            require(retained.bounds(0, .5, BOUNDS).status() == Status.READY,
                    "host callback/model retained after every source facade and session closed");
        }
    }
    private static void consumers() {
        for (boolean ground : List.of(false, true)) {
            try (var mesh = JniGroundContract.imported();
                 var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow();
                 var context = ground ? NativeContext
                                            .ground(mesh, new JniGroundContract.Sampler(),
                                                    new NativeContext.GroundSetup(
                                                        new GroundSource(100, 1, 64, BYTES), BYTES),
                                                    registries,
                                                    new NativeContext.Limits(16, 16, 16, BYTES,
                                                                             BYTES, WORK, BYTES))
                                            .context()
                                            .orElseThrow()
                                      : JniContextContract.context();
                 var profile = JniSessionContract.generatedProfile(ground);
                 var request = context.agent(BODY, BYTES).request().orElseThrow()) {
                var initial = ground ? new State(new Vec3(1, 0, 1), VELOCITY, OptionalLong.of(1), 8)
                                     : JniMovementSourceContract.state(0);
                var terminal = ground
                                   ? new State(new Vec3(3, 0, 3), VELOCITY, OptionalLong.of(1), 8)
                                   : JniMovementSourceContract.state(2);
                request.usingProfile(profile)
                    .in(new JniSessionContract.World())
                    .planning(new JniSessionContract.World())
                    .from(initial)
                    .goal(terminal);
                try (var session = request
                                       .openSession(new NativeSession.Revisions(
                                                        new Revision(800, 1), new Revision(900, 1),
                                                        new Revision(17, 1)),
                                                    new NativeSession.Limits(WORK, BYTES, BYTES))
                                       .session()
                                       .orElseThrow()) {
                    ready(session);
                    admit(session);
                    var driver = new ExecutionDriver(BODY, WORLD, initial);
                    finish(session, driver);
                    require(
                        driver.current.state().position().subtract(terminal.position()).length() <
                                1e-6 &&
                            driver.current.owner().isEmpty(),
                        "generated physical host journey " + ground);
                }
            }
        }
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            ready(session);
            admit(session);
            var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
            begin(session, driver);
            var advance = command(session.propose(driver.current, .25));
            fixture.live.revision = new Revision(7, 3);
            driver.revise();
            try (var changes = NativeChanges
                                   .create(new Revision(900, 1), new Revision(900, 2),
                                           new long[] {0, Long.MIN_VALUE + 15, -1},
                                           new NativeChanges.Limits(16, BYTES, BYTES, WORK, BYTES))
                                   .changes()
                                   .orElseThrow()) {
                var repair =
                    session.update(new JniSessionContract.World(fixture.live.revision, true),
                                   changes, new Revision(17, 2), OptionalLong.empty(), ADMISSION);
                require(repair.committed() &&
                            JniSessionContract.finish(session).status() == Status.NO_PATH,
                        "planning repair while execution unresolved");
            }
            require(session.pending().command().orElseThrow().equals(advance) &&
                        session.admit(new Revision(501, 1), ADMISSION).status() ==
                            Status.AUTHORITY_UNRESOLVED,
                    "repair never replaces command or authority");
            var declined = receipt(driver.apply(toHost(advance), null));
            require(declined.disposition() == Disposition.DECLINED &&
                        snapshot(session.acknowledge(declined)).authority() == Authority.OWNED &&
                        driver.effects == 1,
                    "stale advance declined by real host before effects");
            stop(session, driver);
            require(session.report().status() == Status.NO_PATH,
                    "physical stop and planning outcome remain distinct");
            try (var stop = session.stopped(BYTES).stop().orElseThrow()) {
                require(stop.inspect().observation().source().equals(fixture.live.revision),
                        "current observed stop");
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
        System.out.println("JNI execution " + args[1] + " passed");
    }
}
