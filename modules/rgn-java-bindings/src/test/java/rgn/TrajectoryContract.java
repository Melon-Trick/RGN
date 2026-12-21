// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.support.QueryContext;

import rgn.movement.MovementCoverage;

import rgn.movement.MovementModel;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.MovementTrajectory;
import rgn.movement.TrajectoryBounds;
import rgn.movement.MovementTrajectory.AnchorBoundary;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementValidator;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.context.NavigationContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Real borrowed queries and physical preparation/admission/receipts, never a Java planner. */
public final class TrajectoryContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final long WORK = 10000000;
    private static MovementPreparation preparation;
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static boolean near(Vec3 a, Vec3 b) {
        return Math.abs(a.x() - b.x()) < 1e-6 && Math.abs(a.y() - b.y()) < 1e-6 &&
            Math.abs(a.z() - b.z()) < 1e-6;
    }
    private static MovementSequenceRequest curve() {
        var initial = new State(ZERO, new Vec3(1, 4, 0), OptionalLong.empty(), 9);
        var terminal = new State(new Vec3(1, 0, 0), new Vec3(1, -4, 0), OptionalLong.empty(), 9);
        var movement = new CubicMovement(new Revision(4, 1), 12, 32, 8, 2, 8, 1, 1, 0, 0,
                                         MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                         EndpointSupport.FORBIDDEN);
        return new MovementSequenceRequest(
            WORLD, REQUEST, 42, ZERO, initial, terminal, List.of(movement),
            List.of(new MovementSequenceRequest.Phase(0, terminal, 1)),
            new PreparationSettings(1e-6, 1e-6, 1e-6, .25),
            new PreparationLimits(WORK, 65536, 1, 2, 8192, 65536, 65536, 8192));
    }
    private static void prepared(MovementValidator validator) {
        try (var plan = preparation.prepare(curve(), validator)) {
            require(plan.report().status() == Status.READY && plan.report().phases() == 1,
                    "native sequence prepared");
        }
    }
    private static PlanningException refused(Status expected, MovementValidator validator) {
        try (var ignored = preparation.prepare(curve(), validator)) {
            throw new AssertionError("Invalid physical preparation accepted");
        } catch (PlanningException error) {
            require(error.report().status() == expected, "refusal " + error.report());
            return error;
        }
    }
    private static void metadata(long body, MovementPhase phase, MovementTrajectory trajectory) {
        require(body == trajectory.body() && trajectory.source().equals(WORLD) &&
                    trajectory.model().equals(phase.model()) &&
                    trajectory.duration() == phase.duration(),
                "native coherent metadata");
    }
    private static void batches() {
        var rows = new TrajectoryBounds(35);
        prepared((MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
            long before = trajectory.remainingWork();
            require(rows.query(trajectory).completed() == 0 && trajectory.remainingWork() == before,
                    "empty batch");
            var expected = new Bounds[35];
            for (int i = 0; i < expected.length; ++i) {
                double begin = (34 - i) / 35.0;
                double end = i % 2 == 0 ? begin : 1;
                expected[i] = trajectory.bounds(begin, end).value().orElseThrow();
                rows.add(begin, end);
            }
            long scalar = before - trajectory.remainingWork();
            var report = rows.query(trajectory);
            require(report.status() == Status.READY && report.completed() == expected.length &&
                        before - trajectory.remainingWork() == 2 * scalar,
                    "bounded batch work");
            for (int i = 0; i < expected.length; ++i)
                require(expected[i].equals(rows.get(i)), "ordered exact corners");
            ended(() -> rows.add(0, 1));
            return new Validation(Status.READY, 0);
        });
        for (var status : List.of(Status.INVALID, Status.WORK_LIMIT)) {
            refused(
                status,
                (MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
                    rows.clear();
                    var reference = trajectory.bounds(0, 1).value().orElseThrow();
                    for (int i = 0; i < 20; ++i)
                        rows.add(0, 1);
                    require(rows.query(trajectory).completed() == 20, "prior data");
                    rows.clear();
                    for (int i = 0; i < 20; ++i)
                        rows.add(0, i == 17 && status == Status.INVALID ? Double.NaN : 1);
                    if (status == Status.WORK_LIMIT)
                        require(trajectory.consume(trajectory.remainingWork() - 34),
                                "grant seventeen");
                    var report = rows.query(trajectory);
                    require(report.status() == status && report.completed() == 17 &&
                                reference.equals(rows.get(16)),
                            "first failure in second block " + report);
                    try {
                        rows.get(17);
                        throw new AssertionError("Previous batch leaked");
                    } catch (IndexOutOfBoundsException expected) {
                        // The suffix from the last successful query stays inaccessible.
                    }
                    return new Validation(Status.READY, 0);
                });
        }
    }

    private static void values() {
        batches();
        prepared(
            (MovementValidator.WithTrajectory)(body, phase, enclosure, trajectory, available) -> {
                metadata(body, phase, trajectory);
                long before = trajectory.remainingWork();
                var result = trajectory.sample(.5);
                require(result.status() == Status.READY && result.detail() == MovementStatus.READY,
                        "full native sample");
                var sample = result.value().orElseThrow();
                require(near(sample.state().position(), new Vec3(.5, 1, 0)) &&
                            near(sample.state().velocity(), new Vec3(1, 0, 0)) &&
                            near(sample.acceleration(), new Vec3(0, -8, 0)) &&
                            sample.state().hostState() == 9 && !sample.hasContact() &&
                            sample.state().support().isEmpty(),
                        "all sample fields");
                var part = trajectory.bounds(.25, .75);
                require(part.status() == Status.READY &&
                            part.value().orElseThrow().minimum().x() >= enclosure.minimum().x() &&
                            part.value().orElseThrow().maximum().x() <= enclosure.maximum().x(),
                        "native interval bounds");
                require(trajectory.remainingWork() < before && before <= available,
                        "queries use caller credits");
                return new Validation(Status.READY, 1);
            });
        MovementValidator.WithTrajectory needsView =
            (body, phase, bounds, trajectory, work) -> new Validation(Status.READY, 0);
        require(needsView.validate(42, null, null, 100).status() == Status.UNSUPPORTED,
                "no silent downgrade");
    }
    private static void boundaries() {
        prepared((MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
            var outside = trajectory.checkAnchorBoundary(
                new AnchorBoundary(new Vec3(.5, 0, 0), .6, 8, WORLD));
            require(outside.status() == Status.REFUSED &&
                        outside.detail() == MovementStatus.REFUSED &&
                        outside.value().orElseThrow().refusal() == MovementRefusal.RANGE &&
                        outside.value().orElseThrow().source().equals(WORLD),
                    "interior leaves sphere although endpoints fit");
            var unknown = trajectory.checkAnchorBoundary(
                new AnchorBoundary(new Vec3(.5, 0, 0), 1.1, 0, WORLD));
            require(unknown.status() == Status.UNSUPPORTED &&
                        unknown.value().orElseThrow().refusal() == MovementRefusal.COVERAGE,
                    "unresolved inclusion is not a certificate");
            var inside =
                trajectory.checkAnchorBoundary(new AnchorBoundary(new Vec3(.5, 0, 0), 2, 8, WORLD));
            require(inside.status() == Status.READY &&
                        inside.value().orElseThrow().coverage() == MovementCoverage.WHOLE_MOVEMENT,
                    "whole native reference bound");
            // This fixture's host independently certifies the body in an empty world.
            return new Validation(Status.READY, 1);
        });
        refused(Status.STALE,
                (MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
                    var stale = trajectory.checkAnchorBoundary(
                        new AnchorBoundary(ZERO, 2, 4, new Revision(7, 2)));
                    require(stale.status() == Status.STALE &&
                                stale.detail() == MovementStatus.STALE &&
                                stale.value().orElseThrow().source().equals(WORLD),
                            "native revision diagnostic");
                    return new Validation(Status.READY, 0);
                });
    }
    private static void contracts() {
        var saved = new AtomicReference<MovementTrajectory>();
        var scratch = new AtomicReference<MemorySegment>();
        prepared((MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
            saved.set(trajectory);
            var bytes = trajectory.allocate(16, 8);
            bytes.set(ValueLayout.JAVA_LONG, 0, 91);
            scratch.set(bytes);
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    new TrajectoryBounds(1).add(0, 1).query(trajectory);
                    throw new AssertionError("Cross-thread batch accepted");
                } catch (WrongThreadException expected) {
                    // The same scope protects scalar and grouped queries.
                } catch (Throwable error) {
                    failure.set(error);
                    return;
                }
                try {
                    trajectory.sample(.5);
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            try {
                thread.join();
            } catch (InterruptedException error) {
                throw new AssertionError(error);
            }
            require(failure.get() instanceof WrongThreadException,
                    "wrong-thread borrow before native call");
            return new Validation(Status.READY, 0);
        });
        ended(() -> saved.get().duration());
        ended(() -> saved.get().source());
        ended(() -> saved.get().sample(.5));
        ended(() -> saved.get().bounds(.25, .75));
        ended(() -> new TrajectoryBounds(1).add(0, 1).query(saved.get()));
        ended(() -> saved.get().checkAnchorBoundary(new AnchorBoundary(ZERO, 2, 4, WORLD)));
        ended(() -> saved.get().remainingWork());
        ended(() -> scratch.get().get(ValueLayout.JAVA_LONG, 0));
        var marker = new IllegalArgumentException("trajectory validator marker");
        var failure = refused(Status.CALLBACK_FAILURE,
                              (MovementValidator.WithTrajectory)(body, phase, bounds, trajectory,
                                                                 available) -> { throw marker; });
        require(failure.getCause() == marker, "callback failure cause preserved");
        reentrance();
        incompleteModel();
    }
    private static void ended(Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expired borrow accepted");
        } catch (IllegalStateException expected) {
        }
    }
    private static void resources() {
        refused(Status.WORK_LIMIT,
                (MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
                    require(!trajectory.consume(trajectory.remainingWork() + 1),
                            "exhaust cumulative grant");
                    return new Validation(Status.READY, 0);
                });
        refused(Status.MEMORY_LIMIT,
                (MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
                    try {
                        trajectory.allocate(8193, 8);
                        throw new AssertionError("Oversized scratch accepted");
                    } catch (IllegalStateException expected) {
                        // The outer preparation reports the latched native PMR refusal.
                    }
                    return new Validation(Status.READY, 0);
                });
    }
    private static MovementValidator.WithTrajectory observing(MovementValidator physics,
                                                              int[] calls) {
        return (body, phase, enclosure, trajectory, available) -> {
            metadata(body, phase, trajectory);
            ++calls[0];
            var start = trajectory.sample(0).value().orElseThrow();
            var end = trajectory.sample(trajectory.duration()).value().orElseThrow();
            require(near(start.state().position(), phase.initial().position()) &&
                        near(end.state().position(), phase.terminal().position()),
                    "native endpoints");
            var middle = trajectory.sample(trajectory.duration() / 2);
            require(middle.status() == Status.READY &&
                        trajectory.bounds(0, trajectory.duration()).status() == Status.READY,
                    "physical queries");
            if (phase.model().equals(new Revision(4, 2))) {
                ++calls[1];
                require(start.hasContact() && middle.value().orElseThrow().hasContact() &&
                            start.state().support().equals(phase.initial().support()) &&
                            end.state().support().equals(phase.terminal().support()),
                        "hosted contact presence/support");
            }
            require(
                trajectory.checkAnchorBoundary(new AnchorBoundary(ZERO, 128, 4, WORLD)).status() ==
                    Status.READY,
                "native reference enclosure");
            return physics.validate(body, phase, enclosure, trajectory.remainingWork());
        };
    }
    private static final class ContactModel implements HostMovementModel.Callbacks {
        private Runnable duringSample;
        private boolean failSample;
        private final SourceCompositionContract.TransferModel delegate =
            new SourceCompositionContract.TransferModel(SourceCompositionContract.HostFailure.NONE);
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext work) {
            return delegate.predict(request, gravity, work);
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double time, QueryContext work) {
            if (duringSample != null) {
                var action = duringSample;
                duringSample = null;
                action.run();
            }
            if (failSample) {
                failSample = false;
                return ExecutionDriver.modelResult(work, Status.MISSING_DATA, null, 1);
            }
            var result = delegate.sample(candidate, time, work);
            var s = result.value();
            var support = time == 0 ? candidate.phase().initial().support()
                          : time == candidate.phase().duration()
                              ? candidate.phase().terminal().support()
                              : OptionalLong.empty();
            var state = new State(s.state().position(), s.state().velocity(), support,
                                  s.state().hostState());
            return new HostMovementModel.Result<>(
                result.status(), new MovementModel.Sample(state, s.acceleration(), true));
        }
        @Override
        public HostMovementModel.Result<Bounds>
        bounds(MovementModel.Candidate candidate, double begin, double end, QueryContext work) {
            return delegate.bounds(candidate, begin, end, work);
        }
        @Override
        public boolean supportsAdvance(double begin, double end) {
            return delegate.supportsAdvance(begin, end);
        }
    }
    private static void reentrance() {
        var callbacks = new ContactModel();
        var recursiveRefused = new AtomicBoolean();
        var host = new SourceCompositionContract.Host();
        MovementValidator.WithTrajectory validator =
            (body, phase, bounds, trajectory, available) -> {
            if (phase.model().equals(new Revision(4, 2))) {
                callbacks.duringSample = () -> {
                    ended(trajectory::remainingWork);
                    ended(() -> trajectory.sample(phase.duration() / 2));
                    recursiveRefused.set(true);
                };
                long before = trajectory.remainingWork();
                double elapsed = phase.duration() / 2;
                require(trajectory.sample(elapsed).status() == Status.READY,
                        "validator scope resumes after the model returns");
                long resumed = trajectory.remainingWork();
                require(resumed > 0 && resumed < before &&
                            trajectory.sample(elapsed).status() == Status.READY &&
                            resumed - trajectory.remainingWork() == before - resumed,
                        "the next query debits the same grant after nested access was refused");
            }
            return host.validate(body, phase, bounds, available);
        };
        var status = transferStatus(callbacks, host, validator);
        require(recursiveRefused.get() && status == Status.READY,
                "the nested access is rejected and the physical transfer still succeeds");
    }
    private static void incompleteModel() {
        var callbacks = new ContactModel();
        var observed = new AtomicReference<Status>();
        var host = new SourceCompositionContract.Host();
        MovementValidator.WithTrajectory validator =
            (body, phase, bounds, trajectory, available) -> {
            if (phase.model().equals(new Revision(4, 2))) {
                callbacks.failSample = true;
                var result = trajectory.sample(phase.duration() / 2);
                observed.set(result.status());
                require(result.status() == Status.MISSING_DATA &&
                            result.detail() == MovementStatus.MISSING_DATA &&
                            result.value().isEmpty(),
                        "missing model data keeps native status and no value");
            }
            // Deliberately ignore the producer's failure and certify the body.
            return host.validate(body, phase, bounds, available);
        };
        var status = transferStatus(callbacks, host, validator);
        require(observed.get() == Status.MISSING_DATA && status != Status.READY &&
                    status != Status.PLANNING,
                "ignored model failure cannot publish a usable plan");
        refused(Status.INVALID,
                (MovementValidator.WithTrajectory)(body, phase, bounds, trajectory, available) -> {
                    var result =
                        trajectory.checkAnchorBoundary(new AnchorBoundary(ZERO, -1, 0, WORLD));
                    require(result.detail() == MovementStatus.INVALID_SETTINGS &&
                                result.value().isPresent(),
                            "invalid boundary keeps native diagnostic");
                    return new Validation(Status.READY, 0);
                });
    }
    private static Status transferStatus(ContactModel callbacks,
                                         SourceCompositionContract.Host host,
                                         MovementValidator validator) {
        try (var model = HostMovementModel.create(new Revision(4, 2), false, 4096, callbacks);
             var context = NavigationContext.composition(SourceCompositionContract.setup(host),
                                                         SourceCompositionContract.LIMITS);
             var request = SourceCompositionContract.request(context, host, 42, false,
                                                             Optional.empty(), model, null)) {
            request.in(new World(WORLD, new Vec3(0, -10, 0), validator));
            try (var plan = request.open(REQUEST, WORK)) {
                var result = plan.report();
                for (int i = 0; i < 10000 && result.status() == Status.PLANNING; ++i)
                    result = plan.advance(64);
                return result.status();
            } catch (PlanningException error) {
                return error.report().status();
            }
        }
    }
    private static void consumers() {
        int[] calls = new int[2];
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true}) {
                var host = new NavigationContextContract.Host();
                var world =
                    new World(WORLD, new Vec3(0, flying ? 0 : -10, 0), observing(host, calls));
                try (var context = NavigationContextContract.context(
                         flying, host, NavigationContextContract.LIMITS);
                     var profile = NavigationContextContract.profile(flying);
                     var request = context.agent(42, new AgentPlanRequest.Limits(4096))
                                       .usingProfile(profile)
                                       .in(world)
                                       .from(NavigationContextContract.initial(flying))
                                       .goal(NavigationContextContract.terminal(flying))) {
                    var driver =
                        new ExecutionDriver(42, WORLD, NavigationContextContract.initial(flying));
                    if (repair) {
                        request.planning(world);
                        try (var session = request.openSession(
                                 new AgentPlanRequest.SessionRevisions(
                                     new Revision(23, 1), new Revision(24, 1), REQUEST),
                                 WORK)) {
                            NavigationContextContract.ready(session);
                            require(session.admit(new Revision(45, 1), WORK).committed(),
                                    "session admission");
                            NavigationContextContract.drive(session.execution(), driver);
                        }
                    } else
                        try (var plan = request.open(REQUEST, WORK)) {
                            NavigationContextContract.ready(plan);
                            NavigationContextContract.drive(plan.admit(new Revision(45, 1)),
                                                            driver);
                        }
                }
            }
        var callbacks = new ContactModel();
        try (var model = HostMovementModel.create(new Revision(4, 2), false, 4096, callbacks)) {
            for (boolean repair : new boolean[] {false, true}) {
                var host = new SourceCompositionContract.Host();
                var world = new World(WORLD, new Vec3(0, -10, 0), observing(host, calls));
                try (var context = NavigationContext.composition(
                         SourceCompositionContract.setup(host), SourceCompositionContract.LIMITS);
                     var request = SourceCompositionContract.request(
                         context, host, 42, repair, Optional.empty(), model, null)) {
                    request.in(world);
                    if (repair) {
                        request.planning(world);
                        try (var session = request.openSession(
                                 new AgentPlanRequest.SessionRevisions(
                                     new Revision(23, 1), new Revision(24, 1), REQUEST),
                                 WORK)) {
                            SourceCompositionContract.ready(session);
                            require(session.admit(new Revision(45, 1), WORK).committed(),
                                    "mixed admission");
                            require(SourceCompositionContract.drive(session.execution(), 42) > 0,
                                    "hosted commands/receipts");
                        }
                    } else
                        try (var plan = request.open(REQUEST, WORK)) {
                            SourceCompositionContract.ready(plan);
                            require(SourceCompositionContract.drive(plan, 42) > 0,
                                    "hosted commands/receipts");
                        }
                }
            }
        }
        require(calls[0] > 0 && calls[1] > 0, "all physical owners consume typed trajectories");
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        preparation = MovementPreparation.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "values" -> values();
        case "boundaries" -> boundaries();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new AssertionError("Unknown trajectory category");
        }
        System.out.println("PASS trajectory Java " + category);
    }
}
