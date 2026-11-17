// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.List;
import java.util.Collections;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.BoundSteeringRegistry;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.steering.BoundPhase;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.jni.navigation.steering.PhaseWorld;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRegistry;
import rgn.movement.CubicMovement;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.support.Revision;
import rgn.support.Status;

/** Public phase with a real native owner, model conversion, callbacks and host receipts. */
public final class JniPublicPhaseContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static SteeringPhase.Request limits(SteeringPhase.Request r, long work, long wire,
                                                long conversion, long model) {
        return limits(r, work, wire, conversion, model, r.limits().maximumKeyBytes());
    }
    private static SteeringPhase.Request limits(SteeringPhase.Request r, long work, long wire,
                                                long conversion, long model, long keyBytes) {
        var p = r.physical();
        return new SteeringPhase.Request(
            r.world(), r.body(), r.execution(), r.configuration(), r.observed(), r.duration(),
            r.steering(),
            new Steering.Limits(r.limits().maximumTerms(), keyBytes, wire, conversion,
                                r.limits().maximumScratchBytes(), work),
            new SteeringPhase.PhysicalLimits(p.positionError(), p.velocityError(), p.timeError(),
                                             p.maximumStep(), p.checkBytes(), p.samplingBytes(),
                                             model),
            r.model(), r.intent(), r.responses(), r.registry());
    }
    private static SteeringPhase owner(SteeringPhase.Preparation built) {
        require(built.diagnostics().status() == Status.READY && built.phase().isPresent(),
                "prepared " + built.diagnostics());
        return built.phase().orElseThrow();
    }
    static final class Sampled implements AutoCloseable {
        final JniPublicSteeringHostContract.Host host;
        final SteeringPhase.Request request;
        final ExecutionDriver driver;
        SteeringPhase phase;
        Sampled(boolean ground) {
            host = new JniPublicSteeringHostContract.Host(ground);
            request = host.body.request(host.body.initial(),
                                        new Steering.Epoch(new Revision(22, 1), 0), WORK, BYTES);
            driver = new ExecutionDriver(request.body(), request.world().source(),
                                         request.observed().state());
        }
        void open(SteeringPhase.Request r, SteeringPhase.Boundary boundary) {
            phase = owner(BoundPhase.prepare(r, host, boundary, null));
        }
        void apply(Command command) {
            MovementExecution.References references = null;
            if (command.kind() == CommandKind.ADVANCE) {
                var samples = phase.execution().samplePending(command.sequence(),
                                                              driver.current.source(), 64);
                require(samples.status() == Status.READY, "bounded public samples " + samples);
                var actual = samples.references().orElseThrow();
                var expected = command.end() == 1 ? host.body.middle : host.body.terminal;
                require(actual.end().position().equals(expected.position()) &&
                            actual.end().velocity().equals(expected.velocity()) &&
                            actual.end().hostState() == expected.hostState(),
                        "declared host ticks preserved");
                // This host independently applies unit acceleration between its
                // declared discrete ticks. Sampled zero acceleration is not a force law.
                var force = new Vec3(1, 0, 0);
                references = new MovementExecution.References(
                    new MovementExecution.Reference(actual.begin().position(),
                                                    actual.begin().velocity(), force,
                                                    actual.begin().hostState()),
                    new MovementExecution.Reference(actual.end().position(),
                                                    actual.end().velocity(), force,
                                                    actual.end().hostState()));
            }
            long state =
                command.end() == 1 ? host.body.middle.hostState() : host.body.terminal.hostState();
            var receipt =
                command.kind() == CommandKind.ADVANCE
                    ? driver.apply(command, references,
                                   v -> new State(v.position(), v.velocity(), v.support(), state))
                    : driver.apply(command, references);
            phase.execution().acknowledge(receipt);
        }
        void step() {
            var proposal = phase.execution().propose(driver.current, 1);
            require(proposal.command().isPresent(), "actual command " + proposal);
            apply(proposal.command().orElseThrow());
        }
        void finish() {
            for (int i = 0; i < 8 && phase.execution().report().phase() != Phase.COMPLETED; ++i)
                step();
            require(phase.execution().report().phase() == Phase.COMPLETED &&
                        driver.current.owner().isEmpty(),
                    "observed release completes phase");
        }
        @Override
        public void close() {
            if (phase == null)
                return;
            if (driver.current.owner().isPresent()) {
                phase.execution().requestInterruption();
                step();
            }
            phase.close();
        }
    }
    private static void composition() {
        for (boolean ground : new boolean[] {false, true}) {
            try (var f = new Sampled(ground)) {
                f.open(f.request, null);
                require(f.driver.effects == 0 && f.host.resolves == 1 && f.host.validations == 1,
                        "preparation without effects");
                var view = f.phase.execution();
                require(view == f.phase.execution() && f.phase.frontier().status() == Status.ABSENT,
                        "one borrowed execution view");
                f.finish();
                require(f.driver.current.state().equals(f.host.body.terminal),
                        "actual sampled destination");
            }
        }
        for (boolean guarded : new boolean[] {false, true}) {
            try (var f = new Sampled(false)) {
                var condition = new Steering.Condition(Steering.SupportCondition.ABSENT,
                                                       OptionalDouble.empty());
                var good = f.request.composition();
                // Deliberately invalid fallback must not be converted for the selected branch.
                var bad =
                    new Steering.ExtendedComposition(null, null, null, null, OptionalDouble.empty(),
                                                     null, null, null, null, good.settings());
                var intent = guarded
                                 ? new SteeringPhase.Guarded(
                                       SteeringGuard.selection(new SteeringGuard.Limits(2, 4, 2))
                                           .when(SteeringGuard.test(condition), good)
                                           .otherwise(bad))
                                 : new SteeringPhase.Selected(
                                       Steering.selection(2).when(condition, good).otherwise(bad));
                var built = BoundPhase.prepare(f.request.withIntent(intent), f.host, null, null);
                f.phase = owner(built);
                require(built.diagnostics().branch().orElseThrow() == 0 &&
                            built.diagnostics()
                                .preference()
                                .orElseThrow()
                                .preference()
                                .configuration()
                                .orElseThrow()
                                .equals(f.request.configuration()),
                        "native selection and caller configuration");
                f.finish();
            }
        }
    }
    private static void contracts() {
        try (var f = new Sampled(false)) {
            var r = f.request;
            var wrong = new SteeringPhase.Request(
                r.world(), 99, r.execution(), r.configuration(), r.observed(), r.duration(),
                r.steering(), r.limits(), r.physical(), r.model(), r.intent(), r.responses());
            var refused = BoundPhase.prepare(wrong, f.host, null, null);
            require(refused.phase().isEmpty() && refused.diagnostics().status() == Status.INVALID,
                    "explicit body cannot silently become observed body " + refused);
            f.host.body.collision = true;
            var blocked = BoundPhase.prepare(r, f.host, null, null);
            require(blocked.phase().isEmpty() &&
                        blocked.diagnostics().status() == Status.COLLISION && f.driver.effects == 0,
                    "collision before effect " + blocked);
        }
    }
    private static void ownership() throws Exception {
        try (var f = new Sampled(false)) {
            f.open(f.request, null);
            var view = f.phase.execution();
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    f.phase.frontier();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof ExecutionException &&
                        ((ExecutionException)failure.get()).status() == Status.WRONG_THREAD,
                    "phase thread policy");
            f.finish();
            f.phase.close();
            try {
                view.report();
                throw new AssertionError("closed borrowed view");
            } catch (IllegalStateException expected) {
            }
        }
        try (var f = new Sampled(false)) {
            var cause = new IllegalStateException("public phase host failure");
            f.host.error = cause;
            try {
                BoundPhase.prepare(f.request, f.host, null, null);
                throw new AssertionError("cause lost");
            } catch (ExecutionException error) {
                require(error.status() == Status.CALLBACK_FAILURE && error.getCause() == cause,
                        "first original callback cause");
            }
            f.host.error = null;
            f.host.during = () -> {
                var rejected = BoundPhase.prepare(f.request, f.host, null, null);
                require(rejected.diagnostics().status() == Status.REENTRANT &&
                            rejected.phase().isEmpty(),
                        "synchronous reentrance refused before a second owner");
            };
            f.open(f.request, null);
        }
    }
    private static void resources() {
        try (var f = new Sampled(false)) {
            var condition =
                new Steering.Condition(Steering.SupportCondition.ABSENT, OptionalDouble.empty());
            var value = f.request.composition();
            var selected = new SteeringPhase.Selected(new Steering.Selection(
                Collections.nCopies(512, new Steering.Branch(condition, value)), value, 512));
            var guard = SteeringGuard.test(condition);
            for (int depth = 0; depth < 9; ++depth)
                guard = SteeringGuard.all(guard, guard);
            var guarded = new SteeringPhase.Guarded(
                SteeringGuard.selection(new SteeringGuard.Limits(1, 1024, 16))
                    .when(guard, value)
                    .otherwise(value));
            for (SteeringPhase.Intent intent : List.of(selected, guarded)) {
                var limited = limits(f.request.withIntent(intent), WORK, 4096, BYTES,
                                     f.request.physical().maximumModelBytes());
                var built = BoundPhase.prepare(limited, f.host, null, null);
                require(built.phase().isEmpty() &&
                            built.diagnostics().status() == Status.MEMORY_LIMIT &&
                            f.host.resolves == 0,
                        "selection data shares aggregate input cap " + built);
            }
            var small = f.request.withIntent(new SteeringPhase.Selected(
                new Steering.Selection(List.of(new Steering.Branch(condition, value)), value, 1)));
            var noSelectionScratch =
                limits(small, WORK, BYTES, 0, f.request.physical().maximumModelBytes());
            var rejected = BoundPhase.prepare(noSelectionScratch, f.host, null, null);
            require(rejected.diagnostics().status() == Status.MEMORY_LIMIT &&
                        rejected.phase().isEmpty() && f.host.resolves == 0,
                    "selection scratch remains subject to its own literal cap");
        }
        try (var f = new Sampled(false)) {
            long retainedOnly =
                ((SteeringPhase.SampledModel)f.request.model()).move().maximumBytes();
            var composition = f.request.composition();
            long largestKey = Math.max(
                composition.axes().facing().strategy().getBytes(StandardCharsets.UTF_8).length,
                composition.drive().strategy().getBytes(StandardCharsets.UTF_8).length);
            for (int cap = 0; cap < 4; ++cap) {
                var limited =
                    limits(f.request, cap == 0 ? 0 : WORK, cap == 1 ? 0 : BYTES, 0,
                           cap == 2 ? retainedOnly : f.request.physical().maximumModelBytes(),
                           cap == 3 ? largestKey - 1 : largestKey);
                var built = BoundPhase.prepare(limited, f.host, null, null);
                require(built.phase().isEmpty() &&
                            built.diagnostics().status() ==
                                (cap == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT),
                        "independent refusal " + cap + " " + built);
            }
            require(f.driver.effects == 0 && f.host.validations == 0,
                    "preflight refuses before physical callbacks");
            f.open(limits(f.request, WORK, BYTES, 0, f.request.physical().maximumModelBytes(),
                          largestKey),
                   null);
        }
        long neededWork, neededWire;
        try (var f = new Sampled(false)) {
            var built = BoundPhase.prepare(f.request, f.host, null, null);
            f.phase = owner(built);
            neededWork = built.diagnostics().work();
            var preference = built.diagnostics().preference().orElseThrow().preference();
            neededWire = preference.wireBytes();
            require(neededWork > 0 && preference.conversionPeakBytes() == 0 && neededWire > 0,
                    "direct input debits the wire and model with zero selection scratch");
        }
        for (boolean exact : new boolean[] {true, false}) {
            try (var f = new Sampled(false)) {
                var request = limits(f.request, WORK, neededWire - (exact ? 0 : 1), 0,
                                     f.request.physical().maximumModelBytes());
                var built = BoundPhase.prepare(request, f.host, null, null);
                if (exact) {
                    f.phase = owner(built);
                    require(
                        built.diagnostics().preference().orElseThrow().preference().wireBytes() ==
                            neededWire,
                        "same input charge at the exact wire cap");
                } else {
                    require(built.phase().isEmpty() &&
                                built.diagnostics().status() == Status.MEMORY_LIMIT &&
                                f.host.resolves == 0 && f.host.validations == 0,
                            "one byte short refuses before any physical callback");
                }
            }
        }
        for (boolean exact : new boolean[] {false, true})
            try (var f = new Sampled(false)) {
                var request = limits(f.request, neededWork - (exact ? 0 : 1), BYTES, 0,
                                     f.request.physical().maximumModelBytes());
                var built = BoundPhase.prepare(request, f.host, null, null);
                require(built.diagnostics().status() == (exact ? Status.READY : Status.WORK_LIMIT),
                        "exact/reduced shared work quota " + built);
                if (exact)
                    f.phase = owner(built);
                else
                    require(built.phase().isEmpty() && f.driver.effects == 0,
                            "no owner/effect on quota refusal");
            }
        System.out.println("Public sampled preparation: work=" + neededWork +
                           " wire=" + neededWire + " conversionPeak=0");
    }
    private static void consumers() {
        cubicContinuation();
        try (var f = new Sampled(false)) {
            var saved = new AtomicReference<SteeringPhase.Trajectory>();
            var boundary = new SteeringPhase.Boundary(
                new Revision(900, 1), (permit, input, phase, path, work) -> {
                    saved.set(path);
                    require(path.sample(phase.duration()).status() == Status.READY,
                            "real boundary trajectory");
                    return new SteeringPhase.BoundaryProof(Status.READY, 1);
                });
            f.open(f.request, boundary);
            for (int i = 0; i < 4 && f.phase.frontier().status() != Status.READY; ++i)
                f.step();
            var at = f.phase.frontier().value().orElseThrow();
            require(at.observation().equals(f.driver.current) && at.remainingWork() < WORK &&
                        f.driver.current.owner().orElseThrow().equals(f.request.execution()),
                    "retained original grant/authority");
            try {
                saved.get().sample(1);
                throw new AssertionError("borrow remained live");
            } catch (IllegalStateException expected) {
            }
            var stale = new SteeringPhase.Frontier(at.observation(), new Revision(22, 2),
                                                   at.remainingWork());
            var next = new SteeringPhase.NextPhase(2, f.request.model(), f.request.intent(),
                                                   Optional.empty());
            require(f.phase.continuePhase(stale, next, f.host).diagnostics().status() ==
                        Status.STALE,
                    "stale caller frontier rejected before model conversion");
            var future = new Revision(f.request.world().source().identity(), 2);
            require(f.phase.publishWorld(future, new Revision(22, 2)) == Status.READY &&
                        f.phase.frontier().status() == Status.STALE,
                    "published world invalidates old frontier");
        }
    }
    static void apply(MovementExecution view, ExecutionDriver driver, Command command) {
        MovementExecution.References references = null;
        if (command.kind() == CommandKind.ADVANCE) {
            var sampled = view.samplePending(command.sequence(), driver.current.source(), 64);
            require(sampled.status() == Status.READY, "actual cubic samples");
            references = sampled.references().orElseThrow();
        }
        view.acknowledge(driver.apply(command, references));
    }
    private static void cubicContinuation() {
        var driver = JniSteeringExecutionContract.driver(false);
        var settings = JniSteeringExecutionContract.steeringSettings();
        var description = JniModelOwnersContract.description(false);
        var move = new CubicMovement(
            new Revision(13, 1), description.maximumSpeed(), description.maximumAcceleration(),
            description.maximumRange(), description.maximumDuration(), 1, 1,
            description.costPerSecond(), description.fixedCost(), description.priority(),
            description.metric(), description.contact(), description.endpoints());
        var model = new SteeringPhase.CubicModel(move, OptionalDouble.empty());
        var world = new SteeringPhase.World(driver.current.source(), new Revision(99, 1),
                                            new Vec3(0, 0, 0));
        var request = new SteeringPhase.Request(
            world, driver.current.body(), new Revision(500, 1), new Revision(12, 1), driver.current,
            1, settings.settings(), new Steering.Limits(16, 4096, BYTES, BYTES, BYTES, WORK),
            new SteeringPhase.PhysicalLimits(1e-6, 1e-6, 1e-6, .25, BYTES, BYTES, BYTES), model,
            JniSteeringExecutionContract.direct("rgn.seek", driver.current).value());
        var host = cubicHost();
        var boundary = new SteeringPhase.Boundary(
            new Revision(800, 1),
            (permit, input, phase, path, work) -> new SteeringPhase.BoundaryProof(Status.READY, 1));
        profileContinuation(request, host, boundary);
        var raw = JniSteeringExecutionContract.registry();
        try (var registry = BoundSteeringRegistry.adopt(raw)) {
            final int[] calls = {0};
            require(registry.add("test.phase", SteeringRegistry.Axis.LINEAR,
                                 (input, parameters, context) -> {
                                     ++calls[0];
                                     require(context.consume(1), "selected custom callback work");
                                     return SteeringAlgorithm.Result.velocity(new Vec3(.5, 0, 0));
                                 })
                            .status() == Status.READY,
                    "custom registry");
            try (var phase = owner(BoundPhase.prepare(request, host, boundary, null))) {
                var view = phase.execution();
                for (int i = 0; i < 8 && phase.frontier().status() != Status.READY; ++i)
                    apply(view, driver, view.propose(driver.current, .25).command().orElseThrow());
                var frontier = phase.frontier().value().orElseThrow();
                var direct = new SteeringPhase.Direct(
                    JniSteeringExecutionContract.direct("test.phase", driver.current).value());
                var next = new SteeringPhase.NextPhase(1, model, direct, Optional.of(registry));
                var renewedBoundary =
                    new SteeringPhase.Boundary(new Revision(800, 2), boundary.validator());
                var continued = phase.continuePhase(frontier, next, host, renewedBoundary);
                require(continued.diagnostics().status() == Status.READY && calls[0] == 1 &&
                            continued.diagnostics()
                                    .preference()
                                    .orElseThrow()
                                    .preference()
                                    .wireBytes() > 0 &&
                            continued.proposal().command().orElseThrow().kind() ==
                                CommandKind.TRANSITION &&
                            continued.diagnostics().work() > WORK - frontier.remainingWork(),
                        "same authority/grant continuation " + continued + " calls=" + calls[0]);
                registry.close();
                apply(view, driver, continued.proposal().command().orElseThrow());
                for (int i = 0; i < 8 && phase.frontier().status() != Status.READY; ++i)
                    apply(view, driver, view.propose(driver.current, .25).command().orElseThrow());
                var last = phase.continuePhase(
                    phase.frontier().value().orElseThrow(),
                    new SteeringPhase.NextPhase(
                        1, model,
                        new SteeringPhase.Direct(
                            JniSteeringExecutionContract.direct("rgn.seek", driver.current)
                                .value()),
                        Optional.empty()),
                    host);
                require(last.diagnostics().status() == Status.READY && calls[0] == 1,
                        "absent registry selects builtins; closed previous registry is not reused");
                apply(view, driver, last.proposal().command().orElseThrow());
                for (int i = 0; i < 8 && view.report().phase() != Phase.COMPLETED; ++i)
                    apply(view, driver, view.propose(driver.current, .25).command().orElseThrow());
                require(view.report().phase() == Phase.COMPLETED && driver.current.time() == 3 &&
                            driver.current.owner().isEmpty(),
                        "three real phases under one authority");
            }
        }
    }
    static SteeringPhase.Host cubicHost() {
        return new SteeringPhase.Host() {
            @Override
            public SteeringPhase.Endpoint resolve(SteeringPhase.Locomotion input, long work) {
                var initial = input.observed().state();
                var velocity = input.velocity().orElseThrow();
                require(velocity.y() == 0 && velocity.z() == 0 && initial.velocity().y() == 0 &&
                            initial.velocity().z() == 0 && velocity.x() >= 0,
                        "fixture's affine x-only actuation");
                double x = initial.position().x() +
                           (initial.velocity().x() + velocity.x()) * input.duration() / 2;
                return new SteeringPhase.Endpoint(
                    Status.READY,
                    new State(new Vec3(x, 0, 0), velocity, initial.support(), initial.hostState()),
                    1);
            }
            @Override
            public SteeringPhase.Proof validate(SteeringPhase.Locomotion input, MovementPhase phase,
                                                SteeringPhase.Trajectory path, long work) {
                // Obstacle-free fixture with fixed orientation/body. Endpoint from
                // the affine velocity law above makes this cubic acceleration constant;
                // native bounds cover its full sweep, not only sampled endpoints.
                var bounds = path.bounds(0, phase.duration());
                require(bounds.status() == Status.READY &&
                            path.sample(phase.duration() / 2).status() == Status.READY,
                        "actual continuous cubic queries");
                return new SteeringPhase.Proof(Status.READY, input.observed().source(),
                                               SteeringPhase.Coverage.WHOLE_MOVEMENT, 1);
            }
        };
    }
    private static void profileContinuation(SteeringPhase.Request template, SteeringPhase.Host host,
                                            SteeringPhase.Boundary boundary) {
        var driver = JniSteeringExecutionContract.driver(false);
        String key = "test.phase\u0000é";
        var entry = new MovementCatalogue.Entry(
            key,
            new MovementCatalogue.Declared(new Revision(13, 1),
                                           JniModelOwnersContract.description(false)),
            new MovementCatalogue.Generation(1, List.of(1.0)));
        try (var catalogue =
                 NativeCatalogue
                     .create(new Revision(1, 1), List.of(entry),
                             new NativeCatalogue.Limits(2, 4096, 2, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var selection =
                 NativeSelection
                     .create(catalogue, List.of(key), List.of(),
                             new NativeSelection.Limits(2, 4096, 2, BYTES, BYTES, WORK, BYTES))
                     .selection()
                     .orElseThrow()) {
            var base = JniProfileContract.setupInput(Optional.empty());
            var c = base.common();
            var common = new NativeProfile.Settings(
                c.strategy(), c.search(), c.checks(), c.sequence(), c.execution(),
                c.maximumPathBytes(), c.incremental(),
                Optional.of(JniSteeringExecutionContract.steeringSettings()), c.smoothing(),
                c.following(), c.steeringAvoidance(), c.steeringChoice(), c.domains());
            var setup = new NativeProfile.Input(
                common, base.profile(), base.revisions(), Optional.of(selection),
                Optional.of(new MovementRequest.Policy(true, true, true)), base.internalPolicy(),
                base.externalPolicy(), base.commonRepair(), base.repair());
            try (var profile =
                     NativeProfile.create(setup, JniProfileContract.setupLimits(WORK, BYTES))
                         .profile()
                         .orElseThrow()) {
                var world = new PhaseWorld(template.world(), null);
                var inputs = new NativeInputs.Limits(16, 4096, BYTES, BYTES, BYTES);
                var attempt = new NativeSteeringExecution.Attempt(
                    driver.current, 1, template.execution(), Optional.of(boundary.permit()),
                    new NativeInputs.Composition(template.composition()));
                var limits = new NativeSteeringExecution.Limits(
                    WORK, BYTES, NativeSteeringExecution.controlBytes());
                NativeSteeringExecution.Build built;
                try (var scope = world.attempt(host, boundary)) {
                    var unknown = NativeSteeringExecution.create(
                        profile, null, new NativeInputs.ConfiguredModel("unknown", 4096), world,
                        attempt, limits, inputs, null);
                    require(unknown.report().status() == Status.UNSUPPORTED &&
                                unknown.execution().isEmpty() && driver.current.owner().isEmpty(),
                            "unselected model publishes neither phase nor authority");
                    built = NativeSteeringExecution.create(
                        profile, null, new NativeInputs.ConfiguredModel(key, 4096), world, attempt,
                        limits, inputs, null);
                }
                require(built.report().status() == Status.READY,
                        "native configured model " + built.report());
                try (var phase = BoundPhase.adoptProfile(
                         built.execution().orElseThrow(), world,
                         new SteeringPhase.ProfileLimits(BYTES, 4096, 4096, BYTES, WORK + 1))) {
                    catalogue.close();
                    selection.close();
                    profile.close();
                    var view = phase.execution();
                    for (int i = 0; i < 8 && phase.frontier().status() != Status.READY; ++i)
                        apply(view, driver,
                              view.propose(driver.current, .25).command().orElseThrow());
                    var at = phase.frontier().value().orElseThrow();
                    require(at.remainingWork() == WORK - view.report().work(),
                            "frontier reads actual native grant, not adoption's caller limits");
                    var intent = new SteeringPhase.Direct(
                        JniSteeringExecutionContract.direct("rgn.seek", driver.current).value());
                    require(phase.continueProfilePhase(
                                     at,
                                     new SteeringPhase.ProfileNextPhase("absent", 1, intent, null),
                                     host)
                                    .diagnostics()
                                    .status() == Status.UNSUPPORTED,
                            "unselected model is not invented");
                    var next = phase.continueProfilePhase(
                        at, new SteeringPhase.ProfileNextPhase(key, 1, intent, null), host);
                    require(next.diagnostics().status() == Status.READY,
                            "retained selected model " + next);
                    apply(view, driver, next.proposal().command().orElseThrow());
                    for (int i = 0; i < 8 && view.report().phase() != Phase.COMPLETED; ++i)
                        apply(view, driver,
                              view.propose(driver.current, .25).command().orElseThrow());
                    require(view.report().phase() == Phase.COMPLETED &&
                                driver.current.owner().isEmpty(),
                            "profile continuation uses captured models after setup owners close");
                }
            }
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
        System.out.println("JNI public phase " + category + ": OK");
    }
}
