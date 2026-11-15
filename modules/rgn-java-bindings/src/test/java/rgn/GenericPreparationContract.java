// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.movement.MovementDescription;
import rgn.internal.jni.movement.BoundModel;
import rgn.internal.jni.movement.NativePreparation;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.following.PathFollowing;
import java.nio.file.Path;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementMetric;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementValidator;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.MovementEndpointQueries;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.PreparationSettings;
import rgn.motion.following.OrientedFollowing;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Same behavioral fixture for retiring FFM and JNI; calculations and host effects remain native. */
public final class GenericPreparationContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final long BYTES = 65536, WORK = 1000000;
    private static final MovementModel.CaptureLimits CAPTURE =
        new MovementModel.CaptureLimits(BYTES, 64, BYTES);
    private static final MovementModel.Limits MODEL_LIMITS =
        new MovementModel.Limits(BYTES, BYTES, WORK, BYTES);
    private static final PreparationSettings SETTINGS =
        new PreparationSettings(1e-7, 1e-7, 1e-7, 1);
    private static MovementPreparation.Limits LIMITS = new MovementPreparation.Limits(
        2, BYTES, 16, BYTES, BYTES, BYTES, BYTES, BYTES, BYTES, WORK);
    private static MovementPreparation preparation;
    private static boolean jni;
    private static long callbackBytes() {
        return jni ? NativePreparation.controls().callbackBytes() : 16;
    }
    private static MovementCatalogue.Build createCatalogue(Revision revision,
                                                           List<MovementCatalogue.Entry> entries,
                                                           MovementCatalogue.Limits limits) {
        return jni ? BoundCatalogue.create(revision, entries, limits)
                   : MovementCatalogue.create(revision, entries, limits);
    }
    private static MovementModel.Build sampled(Revision world, long body, SampledMovement trace,
                                               MovementModel.Limits limits) {
        return jni ? BoundModel.sampled(world, body, trace, limits)
                   : MovementModel.sampled(world, body, trace, limits);
    }
    private static HostMovementModel hosted(Revision revision, boolean passive, long bytes,
                                            HostMovementModel.Callbacks callbacks) {
        return jni ? BoundModel.hosted(revision, passive, bytes, callbacks,
                                       HostMovementModel.Capabilities.NONE)
                   : HostMovementModel.create(revision, passive, bytes, callbacks);
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static State state(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    private static MovementCatalogue catalogue(HostMovementModel host, boolean pose) {
        var description = new MovementDescription(
            10, 20, 10, 10, 1, 0, 0, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
            EndpointSupport.FORBIDDEN, OptionalDouble.empty(), pose, Optional.empty());
        MovementCatalogue.Definition definition =
            host == null ? new MovementCatalogue.Declared(new Revision(3, 1), description)
                         : new MovementCatalogue.Hosted(host.info().model(), host);
        var built = createCatalogue(
            new Revision(4, 1),
            List.of(new MovementCatalogue.Entry(
                "move", definition, new MovementCatalogue.Generation(10, List.of(1.0)))),
            new MovementCatalogue.Limits(1, 64, 1, BYTES, BYTES, WORK, BYTES));
        require(built.report().status() == Status.READY, "native catalogue");
        return built.catalogue().orElseThrow();
    }
    private static MovementModel declared(boolean pose) {
        try (var catalogue = catalogue(null, pose)) {
            var result = catalogue.model("move", CAPTURE);
            require(result.status() == Status.READY && result.info().handleBytes() > 0,
                    "capture model");
            return result.model().orElseThrow();
        }
    }
    private static SampledMovement trace(List<SampledMovementStep> steps) {
        return new SampledMovement(new Revision(6, 1), state(0), steps, Contact.ENDPOINT_SUPPORT, 2,
                                   0, 4096);
    }
    private static final class Queries implements MovementEndpointQueries {
        private Revision revision = new Revision(30, 1);
        private QueryContext leaked;
        private MemorySegment scratch;
        private Mode mode = Mode.REGULAR;
        private final RuntimeException failure = new IllegalStateException("host endpoint");
        private Runnable during;
        private int calls, metadata;
        public Revision revision() {
            ++metadata;
            return revision;
        }
        public Result resolve(long query, Context context, QueryContext work) {
            require(query == 99 && context.body() == 42 && context.start().position().x() == 0 &&
                        context.goal().position().x() == 2 &&
                        context.initial().position().x() == context.phase() &&
                        context.elapsed() == context.phase() && context.duration() == 1,
                    "complete endpoint context");
            ++calls;
            leaked = work;
            if (during != null)
                during.run();
            switch (mode) {
            case REFUSE -> {
                return new Result(MovementStatus.REFUSED, MovementRefusal.ENDPOINT,
                                  Optional.empty());
            }
            case LATE_REFUSE -> {
                if (context.phase() == 1)
                    return new Result(MovementStatus.REFUSED, MovementRefusal.CAPABILITY,
                                      Optional.empty());
            }
            case THROW -> throw failure;
            case OVERSPEND ->
                require(!work.consume(work.remainingWork() + 1), "overspend rejected");
            case SCRATCH_FAILURE -> {
                try {
                    work.allocate(Long.MAX_VALUE, 16);
                    throw new AssertionError("scratch accepted");
                } catch (RuntimeException expected) {
                }
            }
            case SCRATCH -> scratch = work.allocate(16, 16);
            case MUTATE -> revision = new Revision(30, revision.revision() + 1);
            default -> {
            }
            }
            var target = state(1);
            if (mode == Mode.POSE)
                target = new State(target.position(), target.velocity(), target.support(), 11);
            return new Result(MovementStatus.READY, MovementRefusal.NONE, Optional.of(target));
        }
    }
    private enum Mode {
        REGULAR,
        REFUSE,
        LATE_REFUSE,
        THROW,
        OVERSPEND,
        SCRATCH_FAILURE,
        SCRATCH,
        MUTATE,
        POSE
    }
    private static MovementPreparation.Request request(MovementModel first, MovementModel second,
                                                       Queries queries,
                                                       MovementPreparation.Limits limits) {
        return new MovementPreparation.Request(
            WORLD, REQUEST, 42, ZERO, state(0), state(2),
            List.of(new MovementPreparation.Phase(first, new MovementPreparation.Query(99), 1),
                    new MovementPreparation.Phase(second, MovementPreparation.Goal.INSTANCE, 1)),
            queries, null, SETTINGS, limits);
    }
    private static final MovementValidator.WithTrajectory VALIDATOR =
        (body, phase, bounds, trajectory, work) -> {
        var end = trajectory.sample(phase.duration());
        require(body == 42 && end.status() == Status.READY, "native trajectory sample");
        var sample = end.value().orElseThrow().state();
        var target = phase.terminal();
        double positionError = Math.hypot(Math.hypot(sample.position().x() - target.position().x(),
                                                     sample.position().y() - target.position().y()),
                                          sample.position().z() - target.position().z());
        double velocityError = Math.hypot(Math.hypot(sample.velocity().x() - target.velocity().x(),
                                                     sample.velocity().y() - target.velocity().y()),
                                          sample.velocity().z() - target.velocity().z());
        require(positionError <= SETTINGS.positionError() &&
                    velocityError <= SETTINGS.velocityError() &&
                    sample.support().equals(target.support()) &&
                    sample.hostState() == target.hostState(),
                "complete trajectory in validator " + sample + " / " + target);
        return new MovementValidator.Validation(Status.READY, 0);
    };
    private static MovementPreparation.Result prepare(MovementPreparation.Request input) {
        return jni ? NativePreparation.prepare(input, VALIDATOR)
                   : preparation.prepare(input, VALIDATOR);
    }
    private static void values() {
        try (var model = declared(false)) {
            var queries = new Queries();
            var result = prepare(request(model, model, queries, LIMITS));
            require(result.report().status() == Status.READY, "prepare " + result);
            var report = result.report();
            require(report.detail() == MovementStatus.READY &&
                        report.refusal() == MovementRefusal.NONE &&
                        report.statistics().preparedPhases() == 2 &&
                        report.statistics().residentBytes() > 0 &&
                        report.statistics().peakRetainedBytes() > 0 &&
                        report.statistics().controlBytes() > 0 &&
                        report.statistics().conversionPeakBytes() > 0 &&
                        report.statistics().planBytes() > 0 &&
                        report.statistics().totalWork() == report.statistics().nativeWork() + 2 &&
                        report.sequence().orElseThrow().queries().orElseThrow().equals(
                            new Revision(30, 1)) &&
                        report.sequence().orElseThrow().source().equals(WORLD) &&
                        report.sequence().orElseThrow().cost() == 2 && queries.calls == 1,
                    "complete native facts");
            try (var plan = result.plan().orElseThrow()) {
                if (jni) {
                    require(BoundPlan.nativeValue(plan).report().snapshot().isEmpty() &&
                                plan.sourceComposition().isEmpty(),
                            "no fabricated search/source snapshot");
                    require(plan.advance(0).status() == Status.READY && plan.report().phases() == 2,
                            "direct plan preserves complete preparation facts");
                    require(plan.cancel().status() == Status.UNSUPPORTED &&
                                plan.phase(0).isPresent(),
                            "direct cancellation keeps its existing role restriction");
                    require(plan.smooth(new PlanSmoothing.Input(REQUEST, new Revision(51, 1),
                                                                new Revision(52, 1), List.of(),
                                                                List.of(), false, WORK, BYTES))
                                    .status() == Status.UNSUPPORTED,
                            "no smoothing configuration is fabricated");
                    var permissions =
                        new PathFollowing.Permissions(new PathFollowing.Guide(REQUEST, 2, 0),
                                                      new Revision(53, 1), List.of(), List.of());
                    require(plan.followingGuide().isEmpty() &&
                                plan.follow(new PathFollowing.Request(
                                                permissions, new Revision(54, 1),
                                                new Revision(40, 1), BYTES, BYTES, WORK))
                                        .status() == Status.UNSUPPORTED,
                            "no following policy is fabricated");
                }
                plan.admit(new Revision(40, 1));
                if (jni)
                    require(plan.report().phases() == 2 && plan.phase(0).isEmpty(),
                            "preparation metadata survives the one real transfer");
                var copied = plan.preparation().orElseThrow();
                require(copied.statistics().equals(report.statistics()) &&
                            copied.sequence().equals(report.sequence()),
                        "native facts after authority transfer");
            }
            try {
                queries.leaked.remainingWork();
                throw new AssertionError("context leaked");
            } catch (IllegalStateException expected) {
            }
            var steps = new ArrayList<SampledMovementStep>();
            steps.add(new SampledMovementStep(state(1), new Bounds(ZERO, new Vec3(1, 0, 0))));
            var created = sampled(WORLD, 42, trace(steps), MODEL_LIMITS);
            require(created.status() == Status.READY && created.info().work() > 0 &&
                        created.info().conversionPeakBytes() > 0,
                    "native sampled factory");
            try (var sampled = created.model().orElseThrow()) {
                steps.clear();
                var prepared = prepare(request(sampled, model, new Queries(), LIMITS));
                require(prepared.report().status() == Status.READY, "native trace owns data");
                prepared.plan().orElseThrow().close();
            }
        }
    }
    private static void contracts() {
        try (var model = declared(false)) {
            var queries = new Queries();
            queries.mode = Mode.REFUSE;
            var result = prepare(request(model, model, queries, LIMITS));
            require(result.report().status() == Status.REFUSED && result.plan().isEmpty() &&
                        result.report().refusal() == MovementRefusal.ENDPOINT,
                    "native refusal preserved");
            queries.mode = Mode.LATE_REFUSE;
            var input = request(model, model, queries, LIMITS);
            input = new MovementPreparation.Request(
                input.world(), input.request(), input.body(), input.gravity(), input.start(),
                input.goal(),
                List.of(input.phases().get(0),
                        new MovementPreparation.Phase(model, new MovementPreparation.Query(99), 1)),
                queries, null, SETTINGS, LIMITS);
            result = prepare(input);
            require(result.plan().isEmpty() && result.report().statistics().preparedPhases() == 1 &&
                        result.report().statistics().peakRetainedBytes() > 0 &&
                        result.report().sequence().isEmpty(),
                    "partial attempt statistics without a plan");
            queries.mode = Mode.THROW;
            result = prepare(request(model, model, queries, LIMITS));
            require(result.report().status() == Status.CALLBACK_FAILURE &&
                        result.report().detail() == MovementStatus.CALLBACK_FAILURE &&
                        result.cause().orElseThrow() == queries.failure,
                    "host cause preserved");
            queries.mode = Mode.MUTATE;
            require(prepare(request(model, model, queries, LIMITS)).report().status() ==
                        Status.STALE,
                    "coherence mutation rejected");
        }
        try (var model = declared(true)) {
            var queries = new Queries();
            queries.mode = Mode.POSE;
            var input = request(model, model, queries, LIMITS);
            var start = new State(input.start().position(), VELOCITY, OptionalLong.empty(), 10);
            var goal = new State(input.goal().position(), VELOCITY, OptionalLong.empty(), 12);
            var posed =
                new MovementPreparation.Request(WORLD, REQUEST, 42, ZERO, start, goal,
                                                input.phases(), queries, null, SETTINGS, LIMITS);
            require(prepare(posed).report().status() == Status.UNSUPPORTED,
                    "pose capability explicit");
            int[] calls = {0};
            OrientedFollowing.PoseSampler sampler = (data, elapsed, available) -> {
                ++calls[0];
                return new OrientedFollowing.PoseSample(Status.READY,
                                                        elapsed == 0 ? data.initial().hostState()
                                                        : elapsed == data.duration()
                                                            ? data.terminal().hostState()
                                                            : data.initial().hostState() + 100,
                                                        1);
            };
            posed =
                new MovementPreparation.Request(WORLD, REQUEST, 42, ZERO, start, goal,
                                                input.phases(), queries, sampler, SETTINGS, LIMITS);
            var result = prepare(posed);
            require(result.report().status() == Status.READY && calls[0] > 0,
                    "existing world pose sampler");
            result.plan().orElseThrow().close();
        }
    }
    private static MovementPreparation.Limits limits(long wire, long callback, long conversion,
                                                     long retained, long plan, long work) {
        return new MovementPreparation.Limits(2, wire, callback, conversion, BYTES, BYTES, retained,
                                              BYTES, plan, work);
    }
    private static void resources() {
        try (var catalogue = catalogue(null, false)) {
            var baseline = catalogue.model("move", CAPTURE);
            var info = baseline.info();
            baseline.model().orElseThrow().close();
            var exact = catalogue.model(
                "move", new MovementModel.CaptureLimits(info.handleBytes(), 64, info.wireBytes()));
            require(exact.status() == Status.READY, "exact model capture grants");
            exact.model().orElseThrow().close();
            require(catalogue
                            .model("move", new MovementModel.CaptureLimits(info.handleBytes() - 1,
                                                                           64, BYTES))
                            .status() == Status.MEMORY_LIMIT,
                    "model handle cap");
            require(catalogue
                            .model("move",
                                   new MovementModel.CaptureLimits(BYTES, 64, info.wireBytes() - 1))
                            .status() == Status.MEMORY_LIMIT,
                    "model capture wire cap");
            require(catalogue.model("unknown", CAPTURE).status() == Status.ABSENT,
                    "unknown model does not manufacture a handle");
        }
        var trace =
            trace(List.of(new SampledMovementStep(state(1), new Bounds(ZERO, new Vec3(1, 0, 0)))));
        var built = sampled(WORLD, 42, trace, MODEL_LIMITS);
        var info = built.info();
        built.model().orElseThrow().close();
        var exactModel =
            sampled(WORLD, 42, trace,
                    new MovementModel.Limits(info.handleBytes(), info.conversionPeakBytes(),
                                             info.work(), info.wireBytes()));
        require(exactModel.status() == Status.READY, "exact sampled factory caps");
        exactModel.model().orElseThrow().close();
        require(
            sampled(WORLD, 42, trace,
                    new MovementModel.Limits(BYTES, info.conversionPeakBytes() - 1, WORK, BYTES))
                    .status() == Status.MEMORY_LIMIT,
            "sampled conversion cap");
        require(sampled(WORLD, 42, trace,
                        new MovementModel.Limits(BYTES, BYTES, info.work() - 1, BYTES))
                        .status() == Status.WORK_LIMIT,
                "sampled work cap");
        require(sampled(WORLD, 42, trace,
                        new MovementModel.Limits(BYTES, BYTES, WORK, info.wireBytes() - 1))
                        .status() == Status.MEMORY_LIMIT,
                "sampled wire cap");
        try (var model = declared(false)) {
            var base = prepare(request(model, model, new Queries(), LIMITS));
            var report = base.report();
            base.plan().orElseThrow().close();
            var stats = report.statistics();
            var exact = limits(report.wireBytes(), callbackBytes(), stats.conversionPeakBytes(),
                               stats.peakRetainedBytes(), stats.planBytes(), stats.totalWork());
            var result = prepare(request(model, model, new Queries(), exact));
            require(result.report().status() == Status.READY, "all exact grants");
            result.plan().orElseThrow().close();
            var lowered = List.of(
                limits(report.wireBytes() - 1, callbackBytes(), BYTES, BYTES, BYTES, WORK),
                limits(BYTES, callbackBytes(), stats.conversionPeakBytes() - 1, BYTES, BYTES, WORK),
                limits(BYTES, callbackBytes(), BYTES, stats.peakRetainedBytes() - 1, BYTES, WORK),
                limits(BYTES, callbackBytes(), BYTES, BYTES, stats.planBytes() - 1, WORK));
            for (var limit : lowered)
                require(prepare(request(model, model, new Queries(), limit)).report().status() ==
                            Status.MEMORY_LIMIT,
                        "independent reduced cap");
            require(prepare(request(model, model, new Queries(),
                                    limits(BYTES, callbackBytes(), BYTES, BYTES, BYTES,
                                           stats.totalWork() - 1)))
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "cumulative work");
            require(prepare(request(model, model, new Queries(),
                                    limits(BYTES, callbackBytes() - 1, BYTES, BYTES, BYTES, WORK)))
                            .report()
                            .status() == Status.MEMORY_LIMIT,
                    "callback payload cap");
            for (var mode : List.of(Mode.OVERSPEND, Mode.SCRATCH_FAILURE)) {
                var queries = new Queries();
                queries.mode = mode;
                result = prepare(request(model, model, queries, LIMITS));
                require(
                    result.report().status() ==
                            (mode == Mode.OVERSPEND ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                        result.plan().isEmpty(),
                    "ignored failure is latched");
            }
            var queries = new Queries();
            queries.mode = Mode.SCRATCH;
            result = prepare(request(model, model, queries, LIMITS));
            require(result.report().status() == Status.READY && !queries.scratch.scope().isAlive(),
                    "scratch expires with callback");
            result.plan().orElseThrow().close();
        }
    }
    private static final class Hosted implements HostMovementModel.Callbacks {
        private int samples;
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext work) {
            return new HostMovementModel.Result<>(
                Status.READY,
                new HostMovementModel.Program(ZERO, ZERO, 3, 0, Contact.ENDPOINT_SUPPORT, 88));
        }
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double elapsed, QueryContext work) {
            ++samples;
            return new HostMovementModel.Result<>(
                Status.READY,
                new MovementModel.Sample(
                    state(candidate.phase().initial().position().x() + elapsed), ZERO, true));
        }
        public HostMovementModel.Result<Bounds>
        bounds(MovementModel.Candidate candidate, double begin, double end, QueryContext work) {
            double x = candidate.phase().initial().position().x();
            return new HostMovementModel.Result<>(
                Status.READY, new Bounds(new Vec3(x + begin, 0, 0), new Vec3(x + end, 0, 0)));
        }
    }
    private static void refuses(Status expected, Runnable action) {
        try {
            action.run();
            throw new AssertionError("missing refusal " + expected);
        } catch (PlanningException error) {
            require(error.report().status() == expected, "typed owner failure");
        }
    }
    private static void drive(NavigationPlan plan) {
        var execution = plan.admit(new Revision(40, 1));
        var driver = new ExecutionDriver(42, WORLD, state(0));
        for (int i = 0; i < 8 && execution.report().phase() != MovementExecution.Phase.COMPLETED;
             ++i) {
            var command = execution.propose(driver.current, 1).command().orElseThrow();
            execution.acknowledge(
                driver.apply(command, ExecutionDriver.references(execution, command)));
        }
        require(execution.report().phase() == MovementExecution.Phase.COMPLETED &&
                    execution.report().authority() == MovementExecution.Authority.FREE &&
                    driver.current.state().position().equals(new Vec3(2, 0, 0)) &&
                    driver.current.owner().isEmpty() && driver.effects == 4,
                "integrated native commands/receipts");
    }
    private static void ownership() throws Exception {
        var failedHost = hosted(new Revision(9, 1), false, BYTES, new Hosted());
        MovementModel failedCapture;
        try (var catalogue = catalogue(failedHost, false)) {
            failedCapture = catalogue.model("move", CAPTURE).model().orElseThrow();
        }
        var failingQuery = new Queries();
        failingQuery.mode = Mode.THROW;
        var failed = prepare(request(failedCapture, failedCapture, failingQuery, LIMITS));
        require(failed.plan().isEmpty() && failed.cause().orElseThrow() == failingQuery.failure,
                "failed preparation releases native references atomically");
        failedCapture.close();
        failedHost.close();
        var callbacks = new Hosted();
        var host = hosted(new Revision(5, 1), false, BYTES, callbacks);
        MovementModel captured;
        try (var catalogue = catalogue(host, false)) {
            captured = catalogue.model("move", CAPTURE).model().orElseThrow();
        }
        var queries = new Queries();
        queries.during = () -> refuses(Status.REENTRANT, captured::close);
        var result = prepare(request(captured, captured, queries, LIMITS));
        require(result.report().status() == Status.READY, "reentrant model close refused");
        var plan = result.plan().orElseThrow();
        captured.close();
        captured.close();
        refuses(Status.AUTHORITY_UNRESOLVED, host::close);
        var wrong = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try {
                host.close();
            } catch (Throwable error) {
                wrong.set(error);
            }
        });
        thread.start();
        thread.join();
        require(wrong.get() instanceof WrongThreadException, "model owner thread");
        int before = callbacks.samples;
        drive(plan);
        require(callbacks.samples > before && queries.metadata > 1,
                "callbacks and queries live after input closure");
        plan.close();
        host.close();
        try (var model = declared(false)) {
            queries = new Queries();
            result = prepare(request(model, model, queries, LIMITS));
            try (var stale = result.plan().orElseThrow()) {
                queries.revision = new Revision(30, 2);
                var execution = stale.admit(new Revision(41, 1));
                var driver = new ExecutionDriver(42, WORLD, state(0));
                var proposal = execution.propose(driver.current, 1);
                require(proposal.command().isEmpty() && driver.effects == 0 &&
                            execution.report().phase() == MovementExecution.Phase.FAILED,
                        "changed endpoint epoch refuses before effect");
            }
        }
    }
    private static MovementModel reinsert(MovementModel model) {
        var built =
            createCatalogue(new Revision(90, 1),
                            List.of(new MovementCatalogue.Entry(
                                "reuse", new MovementCatalogue.Hosted(model.info().model(), model),
                                new MovementCatalogue.Generation(10, List.of(1.0)))),
                            new MovementCatalogue.Limits(1, 64, 1, BYTES, BYTES, WORK, BYTES));
        require(built.report().status() == Status.READY, "common trace insertion");
        try (var catalogue = built.catalogue().orElseThrow()) {
            return catalogue.model("reuse", CAPTURE).model().orElseThrow();
        }
    }
    private static void consumers() {
        try (var model = declared(false)) {
            var result = prepare(request(model, model, new Queries(), LIMITS));
            try (var plan = result.plan().orElseThrow()) {
                drive(plan);
            }
            var trace = sampled(WORLD, 42,
                                trace(List.of(new SampledMovementStep(
                                    state(1), new Bounds(ZERO, new Vec3(1, 0, 0))))),
                                MODEL_LIMITS);
            try (var sampled = trace.model().orElseThrow(); var reinserted = reinsert(sampled)) {
                sampled.close();
                result = prepare(request(reinserted, model, new Queries(), LIMITS));
                try (var plan = result.plan().orElseThrow()) {
                    drive(plan);
                }
            }
            var input = request(model, model, null, LIMITS);
            input = new MovementPreparation.Request(
                WORLD, REQUEST, 42, ZERO, state(0), state(2),
                List.of(new MovementPreparation.Phase(
                            model, new MovementPreparation.Endpoint(state(1)), 1),
                        input.phases().get(1)),
                null, null, SETTINGS, LIMITS);
            result = prepare(input);
            try (var plan = result.plan().orElseThrow()) {
                drive(plan);
            }
        }
    }
    public static void main(String[] args) throws Exception {
        var category = args[1];
        jni = category.startsWith("jni:");
        if (jni) {
            category = category.substring(4);
            NativeLibrary.load(Path.of(args[0]));
            LIMITS = limits(BYTES, callbackBytes(), BYTES, BYTES, BYTES, WORK);
        } else
            preparation = MovementPreparation.load(Path.of(args[0]));
        switch (category) {
        case "values" -> values();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "consumers" -> consumers();
        default -> throw new AssertionError("unknown category");
        }
        System.out.println("PASS generic preparation Java " + args[1]);
    }
}
