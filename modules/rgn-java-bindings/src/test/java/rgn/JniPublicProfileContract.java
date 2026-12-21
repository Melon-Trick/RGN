// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.BoundChoices;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.motion.following.OrientedFollowing;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.MovementPhase;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.profile.NavigationProfile.ConfigurationLimits;
import rgn.support.Revision;
import rgn.support.Status;

/** Real profile captures and public physical phase contracts, with setup owners retired. */
public final class JniPublicProfileContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final String MOVE = "move\u0000é";
    private static final NativeChoice.InspectionLimits READ =
        new NativeChoice.InspectionLimits(4096, 4096, 16, WORK);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Status status, Runnable call) {
        try {
            call.run();
        } catch (ExecutionException e) {
            require(e.status() == status, "exception " + e.status());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    static NativeChoice program(int depth) {
        var predicate = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ABSENT, OptionalDouble.empty()));
        var guard = SteeringGuard.any(predicate,
                                      SteeringGuard.not(SteeringGuard.test(new Steering.Condition(
                                          Steering.SupportCondition.ANY, OptionalDouble.of(.25)))));
        for (int i = 0; i < depth; ++i)
            guard = SteeringGuard.not(guard);
        try (var active = JniStandaloneSteeringContract.recipe("rgn.seek");
             var fallback = JniStandaloneSteeringContract.recipe("rgn.stop")) {
            return NativeChoice
                .program(List.of(new NativeChoice.Branch(guard, active)), fallback,
                         new NativeChoice.ProgramLimits(4, 4096, 4096, BYTES, 4, BYTES, BYTES, WORK,
                                                        BYTES))
                .choice()
                .orElseThrow();
        }
    }
    static final class Host implements SteeringPhase.Host {
        final SteeringPhase.Host actual = JniPublicPhaseContract.cubicHost();
        int resolves;
        RuntimeException error;
        Runnable during;
        @Override
        public SteeringPhase.Endpoint resolve(SteeringPhase.Locomotion value, long work) {
            ++resolves;
            if (error != null)
                throw error;
            if (during != null)
                during.run();
            return actual.resolve(value, work);
        }
        @Override
        public SteeringPhase.Proof validate(SteeringPhase.Locomotion value, MovementPhase phase,
                                            SteeringPhase.Trajectory path, long work) {
            return actual.validate(value, phase, path, work);
        }
    }
    static final class Fixture implements AutoCloseable {
        final NativeProfile profile;
        final boolean program;
        final Host host = new Host();
        final ExecutionDriver driver = JniSteeringExecutionContract.driver(false);
        final SteeringPhase.World world = new SteeringPhase.World(
            driver.current.source(), new Revision(99, 1), new Vec3(0, 0, 0));
        SteeringPhase phase;
        Fixture(NativeChoice choice, boolean program, boolean huge) {
            this(choice, program, huge, false);
        }
        Fixture(NativeChoice choice, boolean program, boolean huge, boolean avoidance) {
            this.program = program;
            var entry = new MovementCatalogue.Entry(
                MOVE,
                new MovementCatalogue.Declared(new Revision(13, 1),
                                               JniModelOwnersContract.description(false)),
                new MovementCatalogue.Generation(1, List.of(1.0)));
            var other = new MovementCatalogue.Entry(
                "unselected",
                new MovementCatalogue.Declared(new Revision(14, 1),
                                               JniModelOwnersContract.description(false)),
                entry.generation());
            try (var catalogue =
                     NativeCatalogue
                         .create(new Revision(1, 1), List.of(entry, other),
                                 new NativeCatalogue.Limits(4, 4096, 8, BYTES, BYTES, WORK, BYTES))
                         .catalogue()
                         .orElseThrow();
                 var selected =
                     NativeSelection
                         .create(catalogue, List.of(MOVE), List.of(),
                                 new NativeSelection.Limits(4, 4096, 8, BYTES, BYTES, WORK, BYTES))
                         .selection()
                         .orElseThrow()) {
                var base = JniProfileContract.setupInput(Optional.empty());
                var c = base.common();
                var common = new NativeProfile.Settings(
                    c.strategy(), c.search(),
                    huge ? new NavigationSections.Checks(Long.MAX_VALUE, 1e-6, 1e-6) : c.checks(),
                    c.sequence(), c.execution(), c.maximumPathBytes(), c.incremental(),
                    Optional.of(JniSteeringExecutionContract.steeringSettings()), c.smoothing(),
                    c.following(),
                    avoidance ? Optional.of(new NavigationSections.Avoidance(
                                    new Revision(99, 1), new OrientedFollowing.Avoidance(0, 8, 8)))
                              : c.steeringAvoidance(),
                    Optional.ofNullable(choice), c.domains());
                var input = new NativeProfile.Input(
                    common, base.profile(), base.revisions(), Optional.of(selected),
                    Optional.of(new MovementRequest.Policy(true, true, true)),
                    base.internalPolicy(), base.externalPolicy(), base.commonRepair(),
                    base.repair());
                var built =
                    NativeProfile.create(input, JniProfileContract.setupLimits(WORK, BYTES));
                require(built.report().status() == Status.READY,
                        "actual profile " + built.report());
                profile = built.profile().orElseThrow();
            }
        }
        SteeringPhase.ProfileRequest request(String key, long work, long wire, long conversion) {
            var observed = driver.current;
            SteeringPhase.Intent intent =
                program ? new SteeringPhase.Acquired(a -> {
                    require(a.branch() == 0, "actual native profile branch");
                    return SteeringProgram.Observation.ready(
                        JniSteeringExecutionContract.direct(null, observed).value());
                })
                        : new SteeringPhase.Direct(
                              JniSteeringExecutionContract.direct("rgn.seek", observed).value());
            return new SteeringPhase.ProfileRequest(
                world, new Revision(500, 1), observed, key, 1,
                new SteeringPhase.ProfileLimits(wire, 4096, 4096, conversion, work), intent, null,
                null);
        }
        SteeringPhase.ProfileRequest request() { return request(MOVE, WORK, BYTES, BYTES); }
        void open(SteeringPhase.Boundary boundary) {
            var built = profile.prepareSteeringPhase(request(), host, boundary);
            require(built.diagnostics().status() == Status.READY && built.phase().isPresent(),
                    "public profile phase " + built);
            phase = built.phase().orElseThrow();
        }
        void step() {
            var view = phase.execution();
            var proposal = view.propose(driver.current, .25);
            require(proposal.command().isPresent(), "actual profile command " + proposal);
            JniPublicPhaseContract.apply(view, driver, proposal.command().orElseThrow());
        }
        void finish() {
            for (int i = 0; i < 32 && phase.execution().report().phase() != Phase.COMPLETED; ++i)
                step();
            require(phase.execution().report().phase() == Phase.COMPLETED &&
                        driver.current.owner().isEmpty(),
                    "observed release");
        }
        @Override
        public void close() {
            if (phase != null) {
                if (driver.current.owner().isPresent()) {
                    phase.execution().requestInterruption();
                    step();
                }
                phase.close();
            }
            profile.close();
        }
    }
    private static void composition() {
        for (boolean program : new boolean[] {false, true}) {
            try (var choice =
                     program ? program(0) : JniStandaloneSteeringContract.recipe("rgn.seek");
                 var f = new Fixture(choice, program, false)) {
                choice.close();
                var captured = f.profile.choice(false, BYTES, READ);
                require(captured.status() == Status.READY && captured.work() > 0,
                        "captured choice " + captured);
                try (var owned = captured.choice().orElseThrow()) {
                    if (owned instanceof SteeringRecipe recipe) {
                        require(recipe.axes().linear().orElseThrow().equals("rgn.seek") &&
                                    recipe.report().keyBytes() == 8,
                                "actual captured recipe keys");
                    } else {
                        var snapshot = ((SteeringProgram)owned).snapshot();
                        var guard = snapshot.branches().getFirst().guard();
                        require(snapshot.nodes() == 4 && guard.kind() == SteeringGuard.Kind.ANY &&
                                    guard.right().kind() == SteeringGuard.Kind.NOT &&
                                    snapshot.choices() == 2,
                                "native metadata decoded as values, no Java selection");
                    }
                    f.open(null);
                    f.profile.close();
                    f.finish();
                    require(f.driver.current.time() == 1 &&
                                f.driver.current.state().position().x() == .5,
                            "profile's actual model and authority survive setup closure");
                    if (owned instanceof SteeringProgram p) {
                        var input = new Steering.Input(
                            f.driver.current.state(), new Revision(12, 1), null, .1,
                            JniSteeringExecutionContract.steeringSettings().settings(),
                            new Steering.Limits(16, 4096, BYTES, BYTES, BYTES, WORK));
                        var result = p.compose(
                            input,
                            a
                            -> SteeringProgram.Observation.ready(
                                JniSteeringExecutionContract.direct(null, f.driver.current)
                                    .value()));
                        require(result.preference().preference().status() == Status.READY,
                                "complete captured program after profile close");
                    }
                }
            }
        }
    }
    private static void contracts() {
        try (var choice = JniStandaloneSteeringContract.recipe("rgn.seek");
             var f = new Fixture(choice, false, false)) {
            var denied =
                f.profile.prepareSteeringPhase(f.request("unselected", WORK, BYTES, BYTES), f.host);
            require(denied.diagnostics().status() == Status.UNSUPPORTED &&
                        denied.phase().isEmpty() && f.host.resolves == 0,
                    "available catalogue entry is not selected implicitly");
            require(f.profile.choice(true, BYTES, READ).status() == Status.ABSENT,
                    "absent repair choice remains absent");
            f.open(null);
            f.finish();
        }
        try (var choice = program(1500); var f = new Fixture(choice, true, false)) {
            var result = f.profile.choice(false, BYTES, READ);
            require(result.status() == Status.READY,
                    "bounded deep metadata adoption " + result.status());
            try (var captured = (SteeringProgram)result.choice().orElseThrow()) {
                require(captured.snapshot().nodes() == 1504 &&
                            captured.snapshot().branches().getFirst().guard().depth() == 1503,
                        "deep forest converted without Java recursion");
            }
        }
    }
    private static void ownership() throws Exception {
        try (var choice = program(0); var f = new Fixture(choice, true, false)) {
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    f.profile.choice(false, BYTES, READ);
                } catch (Throwable e) {
                    failure.set(e);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof ExecutionException &&
                        ((ExecutionException)failure.get()).status() == Status.WRONG_THREAD,
                    "profile capture belongs to creating thread");
            f.host.during = () -> {
                expect(Status.REENTRANT, () -> f.profile.choice(false, BYTES, READ));
                expect(Status.REENTRANT, () -> f.profile.prepareSteeringPhase(f.request(), f.host));
            };
            f.open(null);
            f.finish();
        }
        try (var choice = JniStandaloneSteeringContract.recipe("rgn.seek");
             var f = new Fixture(choice, false, false)) {
            var cause = new IllegalStateException("public profile host cause");
            f.host.error = cause;
            try {
                f.profile.prepareSteeringPhase(f.request(), f.host);
                throw new AssertionError("cause lost");
            } catch (ExecutionException error) {
                require(error.status() == Status.CALLBACK_FAILURE && error.getCause() == cause,
                        "original cause identity through profile consumer");
            }
            f.host.error = null;
            f.open(null);
        }
    }
    private static void choiceKeyLimits(NativeChoice choice) {
        var base = JniProfileContract.setupInput(Optional.of(choice));
        var empty = NativeProfile.Overrides.none();
        var layer = new NativeProfile.Overrides(
            Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
            Optional.empty(), empty.maximumPathBytes(), Optional.empty(), Optional.empty(),
            Optional.empty(), Optional.empty(), Optional.empty(), Optional.of(choice),
            Optional.empty());
        long exact = "rgn.seek".length();
        for (boolean common : new boolean[] {true, false}) {
            for (long maximum : new long[] {0, exact - 1, exact}) {
                var cap = Optional.of(new ConfigurationLimits(maximum, 0, 0));
                var input = new NativeProfile.Input(
                    base.common(), common ? empty : layer, base.revisions(), base.selection(),
                    Optional.empty(), base.internalPolicy(), base.externalPolicy(),
                    base.commonRepair(), base.repair(), base.composition(),
                    common ? Optional.of(layer) : Optional.empty(), common ? cap : Optional.empty(),
                    common ? Optional.empty() : cap, base.preset());
                var built =
                    NativeProfile.create(input, JniProfileContract.setupLimits(WORK, BYTES));
                try (var profile = built.profile().orElse(null)) {
                    require(built.report().status() ==
                                    (maximum == exact ? Status.READY : Status.MEMORY_LIMIT) &&
                                (profile != null) == (maximum == exact),
                            "owned choice respects the layer maximum " + maximum + ": " +
                                built.report());
                }
            }
        }
    }
    private static void resources() {
        try (var recipe = JniStandaloneSteeringContract.recipe("rgn.seek");
             var program = program(0)) {
            choiceKeyLimits(recipe);
            choiceKeyLimits(program);
        }
        try (var choice = program(0); var f = new Fixture(choice, true, false)) {
            var baseline = f.profile.choice(false, BYTES, READ);
            long needed = baseline.work();
            baseline.choice().orElseThrow().close();
            for (boolean exact : new boolean[] {true, false}) {
                var result = f.profile.choice(
                    false, BYTES,
                    new NativeChoice.InspectionLimits(4096, 4096, 16, needed - (exact ? 0 : 1)));
                require(result.status() == (exact ? Status.READY : Status.WORK_LIMIT),
                        "same inspection/conversion budget " + result);
                result.choice().ifPresent(c -> c.close());
            }
            for (int cap = 0; cap < 4; ++cap) {
                var limits = new NativeChoice.InspectionLimits(
                    cap == 1 ? 0 : 4096, cap == 2 ? 0 : 4096, cap == 3 ? 0 : 16, WORK);
                var result = f.profile.choice(false, cap == 0 ? 0 : BYTES, limits);
                require(result.status() == Status.MEMORY_LIMIT && result.choice().isEmpty(),
                        "capture cap refusal " + cap + " " + result);
            }
            for (int cap = 0; cap < 3; ++cap) {
                var result = f.profile.prepareSteeringPhase(f.request(MOVE, cap == 0 ? 0 : WORK,
                                                                      cap == 1 ? 0 : BYTES,
                                                                      cap == 2 ? 0 : BYTES),
                                                            f.host);
                require(result.phase().isEmpty() &&
                            result.diagnostics().status() ==
                                (cap == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT),
                        "preparation cap " + cap + " " + result);
            }
            require(f.driver.effects == 0 && f.host.resolves == 0,
                    "all refusals precede physical effects");
            var measured = f.profile.prepareSteeringPhase(f.request(), f.host);
            f.phase = measured.phase().orElseThrow();
            long wire = measured.diagnostics().preference().orElseThrow().preference().wireBytes();
            require(wire > 0, "profile reports the model lookup and selected observations");
            int resolved = f.host.resolves;
            var shortWire =
                f.profile.prepareSteeringPhase(f.request(MOVE, WORK, wire - 1, BYTES), f.host);
            require(shortWire.phase().isEmpty() &&
                        shortWire.diagnostics().status() == Status.MEMORY_LIMIT &&
                        f.host.resolves == resolved,
                    "profile's input cap is enforced before the endpoint callback");
            var exactWire =
                f.profile.prepareSteeringPhase(f.request(MOVE, WORK, wire, BYTES), f.host);
            try (var phase = exactWire.phase().orElseThrow()) {
                require(
                    exactWire.diagnostics().preference().orElseThrow().preference().wireBytes() ==
                        wire,
                    "profile publishes the exact enforced budget");
            }
            System.out.println("Profile program capture: total inspection/conversion work=" +
                               needed);
        }
        try (var choice = JniStandaloneSteeringContract.recipe("rgn.seek");
             var f = new Fixture(choice, false, true)) {
            var result = f.profile.prepareSteeringPhase(f.request(), f.host);
            require(result.diagnostics().status() == Status.MEMORY_LIMIT &&
                        result.phase().isEmpty() && f.host.resolves == 0,
                    "overflow in independent native caps refuses without budget growth");
        }
    }
    private static void consumers() {
        try (var f = new Fixture(null, false, false, true);
             var population = JniPopulationContract.refreshed(f.driver.current)) {
            var r = f.request();
            var request = new SteeringPhase.ProfileRequest(
                r.world(), r.execution(), r.observed(), r.movement(), r.duration(), r.limits(),
                r.intent(), r.pose(), new SteeringPhase.LocalAvoidance(population, 0, true, null));
            var prepared = f.profile.prepareSteeringPhase(request, f.host);
            require(prepared.diagnostics().status() == Status.READY,
                    "profile independent ORCA " + prepared);
            f.phase = prepared.phase().orElseThrow();
            population.close();
            f.profile.close();
            f.finish();
        }
        try (var f = new Fixture(null, false, false);
             var raw = JniStandaloneSteeringContract.recipe("rgn.seek")) {
            var captured = BoundChoices.adopt(raw, READ);
            try (var recipe = (SteeringRecipe)captured.choice().orElseThrow()) {
                var prepared = f.profile.prepareSteeringPhase(recipe, f.request(), f.host);
                require(prepared.diagnostics().status() == Status.READY,
                        "recipe-bound profile opening");
                f.phase = prepared.phase().orElseThrow();
            }
            f.profile.close();
            f.finish();
        }
        try (var choice = program(0); var f = new Fixture(choice, true, false)) {
            var limits = JniProfileContract.setupLimits(WORK, BYTES);
            var built = f.profile.request(
                new NativeProfile.Request(NativeProfile.Overrides.none(), new Revision(20, 1),
                                          Optional.empty(), Optional.empty(), false),
                new NativeProfile.RequestLimits(WORK, BYTES, limits.conversion(),
                                                limits.resolution()));
            require(built.report().status() == Status.READY,
                    "actual request snapshot " + built.report());
            try (var request = built.profile().orElseThrow()) {
                choice.close();
                f.profile.close();
                var captured = request.choice(false, BYTES, READ);
                require(captured.status() == Status.READY, "request owns inherited choice");
                captured.choice().orElseThrow().close();
                var prepared = request.prepareSteeringPhase(f.request(), f.host);
                require(prepared.diagnostics().status() == Status.READY &&
                            prepared.diagnostics()
                                .preference()
                                .orElseThrow()
                                .preference()
                                .configuration()
                                .orElseThrow()
                                .equals(new Revision(20, 1)),
                        "effective request revision stays native");
                f.phase = prepared.phase().orElseThrow();
            }
            f.finish();
        }
        try (var f = new Fixture(null, false, false)) {
            var permit = new SteeringPhase.Boundary(
                new Revision(800, 1),
                (p, i, phase, path, work) -> new SteeringPhase.BoundaryProof(Status.READY, 1));
            f.open(permit);
            for (int i = 0; i < 8 && f.phase.frontier().status() != Status.READY; ++i)
                f.step();
            var at = f.phase.frontier().value().orElseThrow();
            try (var raw = JniStandaloneSteeringContract.recipe("rgn.seek")) {
                var captured = BoundChoices.adopt(raw, READ);
                try (var recipe = (SteeringRecipe)captured.choice().orElseThrow()) {
                    var intent = new SteeringPhase.Direct(
                        JniSteeringExecutionContract.direct(null, f.driver.current).value());
                    var continued = f.phase.continueProfilePhase(
                        recipe, at, new SteeringPhase.ProfileNextPhase(MOVE, 1, intent, null),
                        f.host);
                    require(continued.diagnostics().status() == Status.READY &&
                                continued.proposal().command().isPresent(),
                            "captured public recipe continues actual selected model " + continued);
                    JniPublicPhaseContract.apply(f.phase.execution(), f.driver,
                                                 continued.proposal().command().orElseThrow());
                }
            }
            f.profile.close();
            f.finish();
            require(f.driver.current.time() == 2 && f.driver.current.state().position().x() == 1.5,
                    "same authority across two profile phases");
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
        System.out.println("JNI public profile " + args[1] + ": OK");
    }
}
