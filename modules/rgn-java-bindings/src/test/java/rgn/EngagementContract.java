// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.support.QueryContext;

import rgn.movement.MovementModel;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.UnaryOperator;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementEngagement;
import rgn.movement.MovementEngagement.EngagementException;
import rgn.movement.MovementMetric;
import rgn.movement.MovementStatus;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.State;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.support.Revision;
import rgn.support.Status;

/** Foreign calls, native models and real host effects/receipts; no Java planner or bounds algorithm. */
public final class EngagementContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final Revision MODEL = new Revision(4, 2);
    private static final long WORK = 10000000;
    private static final MovementEngagement.Limits CAPTURE =
        new MovementEngagement.Limits(65536, 8192);
    private static final MovementEngagement.QueryLimits QUERY =
        new MovementEngagement.QueryLimits(1000, 8192);
    private static MovementPreparation preparation;
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void failure(Status expected, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Missing refusal " + expected);
        } catch (EngagementException error) {
            require(error.status() == expected, "typed failure " + error.status());
        }
    }
    private static State start() { return new State(ZERO, ZERO, OptionalLong.empty(), 9); }
    private static MovementSequenceRequest sequence() {
        var terminal = new State(new Vec3(1, 0, 0), ZERO, OptionalLong.empty(), 9);
        var model = new CubicMovement(new Revision(4, 1), 12, 32, 8, 2, 8, 1, 1, 0, 0,
                                      MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                      EndpointSupport.FORBIDDEN);
        return new MovementSequenceRequest(
            WORLD, REQUEST, 42, ZERO, start(), terminal, List.of(model),
            List.of(new MovementSequenceRequest.Phase(0, terminal, 1)),
            new PreparationSettings(1e-6, 1e-6, 1e-6, .25),
            new PreparationLimits(WORK, 65536, 1, 2, 8192, 65536, 65536, 8192));
    }
    private static final class Basic implements AutoCloseable {
        private final NavigationPlan plan = preparation.prepare(
            sequence(), (body, phase, bounds, work) -> new Validation(Status.READY, 1));
        private final MovementExecution execution = plan.admit(new Revision(45, 1));
        private final ExecutionDriver driver = new ExecutionDriver(42, WORLD, start());
        private void step() {
            var command = execution.propose(driver.current, .25).command().orElseThrow();
            execution.acknowledge(
                driver.apply(command, ExecutionDriver.references(execution, command)));
        }
        private void finish() {
            for (int tick = 0; tick < 32 && execution.report().phase() != Phase.COMPLETED; ++tick)
                step();
            require(execution.report().phase() == Phase.COMPLETED &&
                        execution.report().authority() == Authority.FREE &&
                        driver.current.owner().isEmpty(),
                    "native arrival and observed release");
        }
        @Override
        public void close() {
            plan.close();
        }
    }
    private static void values() {
        MovementEngagement captured;
        try (var basic = new Basic()) {
            basic.step();
            captured = basic.execution.engagement(CAPTURE).orElseThrow();
            var info = captured.info();
            require(info.observation().equals(basic.driver.current) &&
                        info.receiptSequence() == 1 && info.remaining() == 1 &&
                        info.nativeBytes() > 0 && info.wireBytes() == 0,
                    "all native snapshot facts");
            var point = captured.bounds(.5, .5, QUERY);
            require(point.status() == Status.READY && point.detail() == MovementStatus.READY &&
                        point.bounds().orElseThrow().minimum().x() <= .5 &&
                        point.bounds().orElseThrow().maximum().x() >= .5 && point.work() > 0,
                    "real native bounds query");
            basic.finish();
        }
        try (captured) {
            require(captured.bounds(0, captured.info().remaining(), QUERY).status() == Status.READY,
                    "native model retained after plan destruction");
        }
        require(captured.info().remaining() == 1, "copied facts survive close");
        sampled();
    }
    private static void sampled() {
        var initial = new State(ZERO, new Vec3(1, 0, 0), OptionalLong.empty(), 9);
        var terminal = new State(new Vec3(1, 0, 0), initial.velocity(), OptionalLong.empty(), 9);
        var trace = new SampledMovement(
            new Revision(8, 1), initial,
            List.of(new SampledMovementStep(terminal, new Bounds(ZERO, terminal.position()))),
            Contact.ENDPOINT_SUPPORT, 1, 0, 4096);
        var input = new MovementSequenceRequest(
            WORLD, REQUEST, 42, ZERO, initial, terminal, List.of(), List.of(trace),
            List.of(new MovementSequenceRequest.Phase(0, terminal, 1)),
            new PreparationSettings(1e-6, 1e-6, 1e-6, 1),
            new PreparationLimits(WORK, 65536, 1, 2, 8192, 65536, 65536, 8192));
        MovementEngagement held;
        try (var plan = preparation.prepare(
                 input, (body, phase, bounds, work) -> new Validation(Status.READY, 1))) {
            var execution = plan.admit(new Revision(45, 1));
            var driver = new ExecutionDriver(42, WORLD, initial);
            var begin = execution.propose(driver.current, 1).command().orElseThrow();
            execution.acknowledge(
                driver.apply(begin, ExecutionDriver.references(execution, begin)));
            held = execution.engagement(CAPTURE).orElseThrow();
            var advance = execution.propose(driver.current, 1).command().orElseThrow();
            execution.acknowledge(
                driver.apply(advance, ExecutionDriver.references(execution, advance)));
            require(execution.report().phase() == Phase.COMPLETED &&
                        driver.current.owner().isEmpty(),
                    "actual sampled host tick and release");
        }
        try (held) {
            var result = held.bounds(0, 1, QUERY);
            require(result.status() == Status.READY &&
                        result.bounds().orElseThrow().minimum().x() <= 0 &&
                        result.bounds().orElseThrow().maximum().x() >= 1,
                    "sampled native storage retained after plan close");
        }
    }
    private static void contracts() {
        try (var basic = new Basic()) {
            require(basic.execution.engagement(CAPTURE).isEmpty(), "not yet applied");
            var begin = basic.execution.propose(basic.driver.current, .25).command().orElseThrow();
            require(basic.execution.engagement(CAPTURE).isEmpty(),
                    "pending effect has no engagement");
            basic.execution.acknowledge(
                basic.driver.apply(begin, ExecutionDriver.references(basic.execution, begin)));
            try (var captured = basic.execution.engagement(CAPTURE).orElseThrow()) {
                for (double end : new double[] {-1, 2, Double.POSITIVE_INFINITY, Double.NaN}) {
                    var query = captured.bounds(0, end, QUERY);
                    require(query.status() == Status.INVALID &&
                                query.detail() == MovementStatus.INVALID_INPUT &&
                                query.bounds().isEmpty(),
                            "invalid native interval refused without a value");
                }
                basic.execution.requestInterruption();
                require(basic.execution.engagement(CAPTURE).isEmpty(), "interruption requested");
                basic.step();
                require(basic.execution.report().phase() == Phase.INTERRUPTED &&
                            basic.execution.report().authority() == Authority.FREE,
                        "actual host stop receipt");
            }
        }
    }
    private static void resources() {
        try (var basic = new Basic()) {
            basic.step();
            try (var captured = basic.execution.engagement(CAPTURE).orElseThrow()) {
                var info = captured.info();
                try (var exact = basic.execution
                                     .engagement(new MovementEngagement.Limits(info.nativeBytes(), 0))
                                     .orElseThrow()) {
                    require(exact.info().nativeBytes() == info.nativeBytes() &&
                                exact.info().wireBytes() == 0,
                            "exact native cap without FFM storage");
                }
                failure(Status.MEMORY_LIMIT,
                        ()
                            -> basic.execution.engagement(new MovementEngagement.Limits(
                                info.nativeBytes() - 1, info.wireBytes())));
                var used = captured.bounds(0, .5, QUERY);
                var exact =
                    captured.bounds(0, .5, new MovementEngagement.QueryLimits(used.work(), 0));
                require(exact.status() == Status.READY && exact.work() == used.work() &&
                            exact.peakBytes() == 0,
                        "independent exact work and allocation-free native cubic");
                var denied =
                    captured.bounds(0, .5, new MovementEngagement.QueryLimits(used.work() - 1, 0));
                require(denied.status() == Status.WORK_LIMIT &&
                            denied.detail() == MovementStatus.WORK_LIMIT &&
                            denied.bounds().isEmpty(),
                        "work refusal has no bound");
            }
            basic.finish();
        }
        var callbacks = new Model();
        try (var model = HostMovementModel.create(MODEL, false, 4096, callbacks);
             var captured = hosted(model)) {
            for (var status :
                 new Status[] {Status.MISSING_DATA, Status.ALLOCATION_FAILURE, Status.STALE}) {
                callbacks.refusal = status;
                var result = captured.bounds(0, 0, QUERY);
                require(result.status() == status && result.bounds().isEmpty(),
                        "host refusal preserved " + status);
            }
            callbacks.overwork = true;
            require(captured.bounds(0, 0, QUERY).status() == Status.WORK_LIMIT,
                    "ignored host overspend refused");
            require(captured.bounds(0, 0, QUERY).status() == Status.READY,
                    "next explicit grant works");
        }
    }
    private static final class Model implements HostMovementModel.Callbacks {
        private final SourceCompositionContract.TransferModel delegate =
            new SourceCompositionContract.TransferModel(SourceCompositionContract.HostFailure.NONE);
        private Status refusal;
        private boolean overwork;
        private Runnable onBounds;
        private int enclosures;
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext available) {
            return delegate.predict(request, gravity, available);
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double elapsed, QueryContext available) {
            return delegate.sample(candidate, elapsed, available);
        }
        @Override
        public HostMovementModel.Result<Bounds> bounds(MovementModel.Candidate candidate,
                                                       double begin, double end,
                                                       QueryContext available) {
            ++enclosures;
            if (onBounds != null) {
                var action = onBounds;
                onBounds = null;
                action.run();
            }
            if (refusal != null) {
                var result = refusal;
                refusal = null;
                return ExecutionDriver.modelResult(available, result, null, 1);
            }
            var result = delegate.bounds(candidate, begin, end, available);
            if (overwork) {
                overwork = false;
                return ExecutionDriver.modelResult(available, Status.READY, result.value(),
                                                   available.remainingWork() + 1);
            }
            return result;
        }
        @Override
        public boolean supportsAdvance(double begin, double end) {
            return delegate.supportsAdvance(begin, end);
        }
    }
    private static MovementEngagement hosted(HostMovementModel model) {
        var host = new SourceCompositionContract.Host();
        MovementEngagement held = null;
        boolean returned = false;
        try (var context = NavigationContext.composition(SourceCompositionContract.setup(host),
                                                         SourceCompositionContract.LIMITS);
             var request = SourceCompositionContract.request(context, host, 42, false,
                                                             Optional.empty(), model, null);
             var plan = request.open(REQUEST, WORK)) {
            SourceCompositionContract.ready(plan);
            var execution = plan.admit(new Revision(45, 1));
            var driver = new ExecutionDriver(42, WORLD, SourceCompositionContract.floor(1, 1));
            for (int tick = 0; tick < 1000 && execution.report().phase() != Phase.COMPLETED;
                 ++tick) {
                var command = execution.propose(driver.current, .125).command().orElseThrow();
                execution.acknowledge(driver.apply(command,
                                                   ExecutionDriver.references(execution, command),
                                                   SourceCompositionContract::observeContact));
                if (held == null && command.phase().model().equals(MODEL))
                    held = execution.engagement(CAPTURE).orElse(null);
            }
            require(held != null && execution.report().phase() == Phase.COMPLETED &&
                        execution.report().authority() == Authority.FREE,
                    "hosted phase then released journey");
            returned = true;
            return held;
        } finally {
            if (!returned && held != null)
                held.close();
        }
    }
    private static void ownership() throws InterruptedException {
        try (var basic = new Basic()) {
            basic.step();
            try (var capture = basic.execution.engagement(CAPTURE).orElseThrow()) {
                var wrong = new AtomicReference<Throwable>();
                var thread = Thread.ofVirtual().start(() -> {
                    try {
                        try {
                            basic.execution.engagement(CAPTURE);
                            throw new AssertionError("Foreign capture succeeded");
                        } catch (ExecutionException expected) {
                            require(expected.status() == Status.WRONG_THREAD,
                                    "typed foreign execution refusal");
                        }
                        try {
                            capture.close();
                            throw new AssertionError("Foreign retirement succeeded");
                        } catch (WrongThreadException expected) {
                            // The copied observation can still be inspected by Java.
                        }
                    } catch (Throwable error) {
                        wrong.set(error);
                    }
                });
                thread.join();
                basic.finish();
                if (wrong.get() != null)
                    throw new AssertionError("Foreign-thread engagement policy", wrong.get());
                require(capture.bounds(0, 0, QUERY).status() == Status.READY,
                        "foreign capture and retirement leave the valid snapshot usable");
            }
        }
        var callbacks = new Model();
        var model = HostMovementModel.create(MODEL, false, 4096, callbacks);
        var captured = hosted(model);
        try {
            int before = callbacks.enclosures;
            require(captured.bounds(0, 0, QUERY).status() == Status.READY &&
                        callbacks.enclosures > before,
                    "host callbacks invoked after every original plan/context/profile is closed");
            try {
                model.close();
                throw new AssertionError("Captured model closed");
            } catch (PlanningException error) {
                require(error.report().status() == Status.AUTHORITY_UNRESOLVED,
                        "model still shared");
            }
            callbacks.onBounds = () -> {
                failure(Status.REENTRANT, () -> captured.bounds(0, 0, QUERY));
                failure(Status.REENTRANT, captured::close);
            };
            require(captured.bounds(0, 0, QUERY).status() == Status.READY,
                    "refused recursion leaves valid outer query");
            var error = new AtomicReference<Throwable>();
            var wrong = new Thread(() -> {
                try {
                    captured.bounds(0, 0, QUERY);
                } catch (Throwable failure) {
                    error.set(failure);
                }
            });
            wrong.start();
            wrong.join();
            require(error.get() instanceof WrongThreadException, "owner-thread query");
        } finally {
            captured.close();
        }
        captured.close();
        try {
            captured.bounds(0, 0, QUERY);
            throw new AssertionError("Closed query accepted");
        } catch (IllegalStateException expected) {
        }
        model.close();
    }
    private static void inspectAndDrive(MovementExecution execution, ExecutionDriver driver,
                                        UnaryOperator<State> contacts,
                                        List<MovementEngagement> held) {
        for (int tick = 0; tick < 10000 && execution.report().phase() != Phase.COMPLETED; ++tick) {
            var command = execution.propose(driver.current, .125).command().orElseThrow();
            execution.acknowledge(
                driver.apply(command, ExecutionDriver.references(execution, command), contacts));
            if (held.size() < 2) {
                var capture = execution.engagement(CAPTURE);
                if (capture.isPresent()) {
                    var snapshot = capture.orElseThrow();
                    require(snapshot.info().observation().equals(driver.current) &&
                                snapshot.info().receiptSequence() == command.sequence(),
                            "capture is the exact applied receipt");
                    require(snapshot.bounds(0, snapshot.info().remaining(), QUERY).status() ==
                                Status.READY,
                            "consumer native reference enclosure");
                    held.add(snapshot);
                }
            }
        }
        require(execution.report().phase() == Phase.COMPLETED &&
                    execution.report().authority() == Authority.FREE &&
                    driver.current.owner().isEmpty() && !held.isEmpty(),
                "full physical arrival without snapshot authority");
    }
    private static void afterOwners(List<MovementEngagement> held) {
        try {
            for (var captured : held)
                require(captured.bounds(0, captured.info().remaining(), QUERY).status() ==
                            Status.READY,
                        "shared native model after all owners closed");
        } finally {
            for (var captured : held)
                captured.close();
        }
    }
    private static void consumers() {
        try (var basic = new Basic()) {
            basic.step();
            try (var first = basic.execution.engagement(CAPTURE).orElseThrow()) {
                basic.step();
                try (var next = basic.execution.engagement(CAPTURE).orElseThrow()) {
                    var a = first.bounds(0, 0, QUERY).bounds().orElseThrow();
                    var b = next.bounds(0, 0, QUERY).bounds().orElseThrow();
                    double x = basic.driver.current.state().position().x();
                    require(first.info().receiptSequence() == 1 && first.info().remaining() == 1 &&
                                next.info().receiptSequence() == 2 && next.info().remaining() == .75 &&
                                a.minimum().x() <= 0 && a.maximum().x() < b.minimum().x() &&
                                b.minimum().x() <= x && b.maximum().x() >= x,
                            "each snapshot bounds time from its own observed receipt");
                    basic.finish();
                    require(basic.execution.engagement(CAPTURE).isEmpty(),
                            "released execution has no new engagement");
                }
            }
        }
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true}) {
                var held = new ArrayList<MovementEngagement>();
                var host = new NavigationContextContract.Host();
                try (var context = NavigationContextContract.context(
                         flying, host, NavigationContextContract.LIMITS);
                     var profile = NavigationContextContract.profile(flying);
                     var request = context.agent(42, new AgentPlanRequest.Limits(4096))
                                       .usingProfile(profile)
                                       .in(NavigationContextContract.world(flying, host))
                                       .from(NavigationContextContract.initial(flying))
                                       .goal(NavigationContextContract.terminal(flying))) {
                    var driver =
                        new ExecutionDriver(42, WORLD, NavigationContextContract.initial(flying));
                    if (repair) {
                        request.planning(NavigationContextContract.world(flying, host));
                        try (var session = request.openSession(
                                 new AgentPlanRequest.SessionRevisions(
                                     new Revision(23, 1), new Revision(24, 1), REQUEST),
                                 WORK)) {
                            NavigationContextContract.ready(session);
                            require(session.admit(new Revision(45, 1), WORK).committed(),
                                    "session admission");
                            inspectAndDrive(session.execution(), driver, UnaryOperator.identity(),
                                            held);
                        }
                    } else
                        try (var plan = request.open(REQUEST, WORK)) {
                            NavigationContextContract.ready(plan);
                            inspectAndDrive(plan.admit(new Revision(45, 1)), driver,
                                            UnaryOperator.identity(), held);
                        }
                } finally {
                    afterOwners(held);
                }
            }
        for (boolean repair : new boolean[] {false, true}) {
            var held = new ArrayList<MovementEngagement>();
            var host = new SourceCompositionContract.Host();
            try (var context = NavigationContext.composition(SourceCompositionContract.setup(host),
                                                             SourceCompositionContract.LIMITS);
                 var request = SourceCompositionContract.request(context, host, 42, repair,
                                                                 Optional.empty(), null, null)) {
                var driver = new ExecutionDriver(42, WORLD, SourceCompositionContract.floor(1, 1));
                if (repair)
                    try (var session = request.openSession(
                             new AgentPlanRequest.SessionRevisions(new Revision(23, 1),
                                                                   new Revision(24, 1), REQUEST),
                             WORK)) {
                        SourceCompositionContract.ready(session);
                        require(session.admit(new Revision(45, 1), WORK).committed(),
                                "mixed session admission");
                        inspectAndDrive(session.execution(), driver,
                                        SourceCompositionContract::observeContact, held);
                    }
                else
                    try (var plan = request.open(REQUEST, WORK)) {
                        SourceCompositionContract.ready(plan);
                        inspectAndDrive(plan.admit(new Revision(45, 1)), driver,
                                        SourceCompositionContract::observeContact, held);
                    }
            } finally {
                afterOwners(held);
            }
        }
    }
    public static void main(String[] args) throws Exception {
        preparation = MovementPreparation.load(Path.of(args[0]));
        switch (args[1]) {
        case "values" -> values();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new AssertionError("Unknown category");
        }
        System.out.println("PASS engagement Java " + args[1]);
    }
}
