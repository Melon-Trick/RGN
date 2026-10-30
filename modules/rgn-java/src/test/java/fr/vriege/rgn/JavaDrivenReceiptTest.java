package fr.vriege.rgn;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.NativeAbiLayoutTest;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.motion.execution.NativeDrivenReceipt;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationActions;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationStatus;
import fr.vriege.rgn.navigation.coordination.TimedPoint;
import fr.vriege.rgn.navigation.engine.NavigationEngineAgentState;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.rgn.navigation.models.DrivenActionPrediction;
import fr.vriege.rgn.navigation.models.DrivenConfig;
import fr.vriege.rgn.navigation.models.DrivenState;
import fr.vriege.rgn.navigation.models.DrivenStepOrigin;
import fr.vriege.rgn.navigation.models.MotionControl;
import fr.vriege.rgn.navigation.models.MotionEnvironment;
import fr.vriege.rgn.navigation.models.MotionState;
import fr.vriege.rgn.navigation.models.MotionStep;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementSupport;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import java.lang.foreign.Arena;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

/** Only receipt transport, its resource boundaries and the direct legacy driven consumer. */
final class JavaDrivenReceiptTest {
    private JavaDrivenReceiptTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static DrivenState state(Vec3 position, float direction) {
        return new DrivenState(
                new MotionStep(
                        new MotionState(position, new Vec3(direction, 0, 0), Vec3.UP, Vec3.ZERO, Vec3.ZERO, 0, 0),
                        Vec3.ZERO,
                        Vec3.ZERO,
                        0,
                        0,
                        false),
                MotionControl.defaults(),
                Vec3.ZERO,
                MovementSupport.SUPPORTED);
    }

    @SuppressWarnings("try") // Closing a borrowed controller is deliberately rejected.
    private static void controllers(RGN sdk, boolean flight, boolean reverse, float offset) {
        float direction = reverse ? -1 : 1;
        var start = new Vec3(-4 * direction, offset, 0);
        var goal = new Vec3(4 * direction, offset, 0);
        var observed = state(start, direction);
        var environment =
                flight ? new MotionEnvironment(Vec3.ZERO, Vec3.UP, 1, 0, false) : MotionEnvironment.defaults();
        var config = DrivenConfig.configure(c -> c.parking().environment(environment));
        var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        try (var engine = sdk.createNavigationEngine();
                var agent =
                        engine.agent(c -> c.flight().radius(.25f).height(.5f).speed(2));
                var controller = sdk.createMovementController(profile, MovementControllerConfig.defaults());
                var model = flight
                        ? sdk.motionModels()
                                .sixDof(c -> c.maximumControlTorque(Vec3.ZERO).stallSpeed(0))
                        : sdk.motionModels().groundVehicle();
                var table = sdk.reservations(c -> c.maximumPoints(1000))) {
            engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(new Vec3(-12, -12, -4), new Vec3(12, 12, 8)),
                            c -> c.voxelSize(.5f));
            agent.navigate(start, goal);
            try (var plan = agent.motionPlan()) {
                controller.setMotionPlan(plan);
            }
            try (var copy = controller.snapshot()) {
                var old = copy.drive(model, observed, .02f, config);
                var current = controller.driveWithReceipt(model, observed, .02f, config);
                check(
                        current.result().equals(old) && controller.progress().equals(copy.progress()),
                        "entire model result and progress match legacy");
                check(
                        current.receipt().orElseThrow().origin() == DrivenStepOrigin.MODEL
                                && current.receipt().orElseThrow().constraint().isEmpty(),
                        "origin-only model contract");
            }
            try (var plan = agent.motionPlan()) {
                controller.setMotionPlan(plan);
            }
            controller.braking(true);
            try (var copy = controller.snapshot()) {
                var old = copy.drive(model, observed, .02f, config);
                var current = controller.driveWithReceipt(
                        model, observed, .02f, c -> c.parking().environment(environment));
                check(
                        current.result().equals(old) && controller.progress().equals(copy.progress()),
                        "entire parking result and progress match legacy");
                check(
                        current.receipt().orElseThrow().origin() == DrivenStepOrigin.HOST_PARKING
                                && current.receipt().orElseThrow().constraint().isEmpty(),
                        "parking does not invent a stamp");
            }
            try (var plan = agent.motionPlan()) {
                controller.setMotionPlan(plan);
            }
            controller.braking(false);
            check(table.advance(1, 0) == ReservationStatus.SUCCESS, "hold clock");
            check(
                    table.reserve(1, 1, 1.001f, List.of(new TimedPoint(start, 0), new TimedPoint(start, 2)))
                                    .status()
                            == ReservationStatus.SUCCESS,
                    "hold publication");
            var binding = ReservationExecution.of(table, 1, 1).body(1, Vec3.ZERO);
            try (var copy = controller.snapshot()) {
                var old = copy.reservedDrive(model, observed, .02f, config, binding);
                var current = controller.reservedDriveWithReceipt(
                        model, observed, .02f, c -> c.parking().environment(environment), binding);
                check(
                        current.result().equals(old) && controller.progress().equals(copy.progress()),
                        "entire hold result and progress match legacy");
                check(
                        current.result().waiting()
                                && current.receipt().orElseThrow().origin() == DrivenStepOrigin.RESERVED_HOLD
                                && current.receipt().orElseThrow().constraint().isEmpty(),
                        "admitted hold producer");
            }
            var before = controller.progress();
            for (float dt : new float[] {0, -.02f, Float.NaN, Float.POSITIVE_INFINITY}) {
                boolean refused = false;
                try {
                    controller.driveWithReceipt(model, observed, dt, config);
                } catch (RuntimeException expected) {
                    refused = true;
                }
                check(
                        refused && controller.progress().equals(before),
                        "API error cannot publish a result or advance progress");
            }
            try (var bad = sdk.motionModels().custom("receipt-borrow", (s, c, e, dt) -> {
                controller.close();
                return MotionStep.defaults();
            })) {
                boolean refused = false;
                try {
                    controller.driveWithReceipt(bad, observed, .02f, config);
                } catch (RuntimeException expected) {
                    refused = true;
                }
                check(
                        refused
                                && !controller.isClosed()
                                && controller.progress().equals(before),
                        "callback borrow failure preserves live owner");
            }
            var resumed = controller.driveWithReceipt(model, observed, .02f, config);
            check(resumed.receipt().isPresent(), "callback failure does not poison later receipt call");
            var stale = ReservationExecution.of(table, 2, 1).body(1, Vec3.ZERO);
            var rejected = controller.reservedDriveWithReceipt(model, observed, .02f, config, stale);
            check(
                    rejected.receipt().isEmpty()
                            && !rejected.result().driven().movement().valid(),
                    "reservation refusal publishes no producer");

            agent.navigateThrough(start, List.of(start, goal));
            var masked = agent.driveWithReceipt(model, observed, .02f, config);
            check(
                    masked.receipt().isEmpty()
                            && !masked.result().navigation().movement().valid()
                            && masked.result().movement().movement().valid(),
                    "Engine final gate hides a raw body and its receipt");
            agent.navigate(start, goal);
            TrajectoryConstraintStamp stamp;
            try (var plan = agent.motionPlan();
                    var leaf = plan.segment(0)) {
                stamp = leaf.plan().diagnostics().constraintStamp().orElseThrow();
            }
            var moved = agent.driveWithReceipt(
                    model, observed, .02f, c -> c.parking().environment(environment));
            check(
                    moved.receipt().orElseThrow().origin() == DrivenStepOrigin.MODEL
                            && moved.receipt()
                                    .orElseThrow()
                                    .constraint()
                                    .orElseThrow()
                                    .equals(stamp),
                    "Engine receipt preserves complete native source stamp");
            agent.navigate(start, goal);
            var legacy = agent.drive(model, observed, .02f, config);
            check(
                    legacy.movement().equals(moved.result().movement())
                            && legacy.navigation()
                                    .movement()
                                    .equals(moved.result().navigation().movement())
                            && legacy.navigation().state()
                                    == moved.result().navigation().state()
                            && legacy.navigation().pathStatus()
                                    == moved.result().navigation().pathStatus()
                            && legacy.navigation()
                                    .progress()
                                    .equals(moved.result().navigation().progress())
                            && legacy.navigation().segmentIndex()
                                    == moved.result().navigation().segmentIndex()
                            && legacy.navigation().segmentCount()
                                    == moved.result().navigation().segmentCount()
                            && legacy.navigation()
                                    .destination()
                                    .equals(moved.result().navigation().destination())
                            && legacy.navigation().traversingTransition()
                                    == moved.result().navigation().traversingTransition(),
                    "legacy Engine branch preserves proposal and lifecycle except the new request identity");
            System.out.println("Java_receipt_controller flight=" + flight + " reverse=" + reverse + " offset=" + offset
                    + " model=1 parking=1 hold=1 invalid=4 masked=1 stamp=1 legacy_engine=1");
        }
    }

    private static void actions(RGN sdk, boolean reverse, float offset, boolean interrupt) {
        float direction = reverse ? -1 : 1;
        var start = new Vec3(reverse ? 9 : 1, 2, 2 + offset);
        var goal = new Vec3(reverse ? 1 : 9, 2, 2 + offset);
        long identity = NavigationActions.identifier("test.java-receipt-action");
        var calls = new AtomicInteger();
        var config = DrivenConfig.configure(c -> c.parking().actions((context, previous, dt) -> {
            calls.incrementAndGet();
            if (interrupt) {
                var body = state(previous.motion().state().position(), direction);
                return context.brakingRequested()
                        ? DrivenActionPrediction.interrupted(body)
                        : new DrivenActionPrediction(body, false);
            }
            var old = previous.motion().state();
            var next = new MotionState(
                    context.traversal().landing(),
                    old.forward(),
                    old.up(),
                    new Vec3(direction, 0, 0),
                    Vec3.ZERO,
                    123,
                    3);
            return new DrivenActionPrediction(
                    new DrivenState(
                            new MotionStep(next, Vec3.ZERO, Vec3.ZERO, 0, 0, false),
                            previous.control(),
                            Vec3.ZERO,
                            MovementSupport.SUPPORTED),
                    true);
        }));
        try (var engine = sdk.createNavigationEngine();
                var agent = engine.agent(c -> c.flight()
                        .actions(List.of(identity))
                        .radius(.25f)
                        .height(.5f)
                        .speed(2));
                var model = sdk.motionModels().groundVehicle()) {
            var left = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(new Vec3(0, 0, offset), new Vec3(4, 4, 4 + offset)),
                            c -> c.voxelSize(.5f));
            var right = engine.geometry()
                    .volume(
                            new TriangleMesh(new float[0]),
                            new Bounds3(new Vec3(6, 0, offset), new Vec3(10, 4, 4 + offset)),
                            c -> c.voxelSize(.5f));
            engine.connect(
                    left,
                    right,
                    link -> link.at(new Vec3(3, 2, 2 + offset), new Vec3(7, 2, 2 + offset))
                            .action(identity)
                            .bidirectional(true));
            engine.actions()
                    .register(
                            NavigationActionTarget.ACTION,
                            identity,
                            new NavigationActionPolicy(2, 10).withLandingSupport(true));
            agent.navigate(start, goal);
            var observed = state(start, direction);
            int predictions = 0, acknowledgements = 0, modelAcknowledgements = 0;
            var terminal = interrupt ? NavigationEngineAgentState.CANCELLED : NavigationEngineAgentState.SUCCEEDED;
            for (int tick = 0; tick < 4096 && agent.status().state() != terminal; ++tick) {
                var pending = agent.pendingAction();
                TrajectoryConstraintStamp stamp;
                try (var plan = agent.motionPlan();
                        var leaf = plan.segment(agent.status().segmentIndex())) {
                    stamp = leaf.plan().diagnostics().constraintStamp().orElseThrow();
                }
                if (interrupt && pending.isPresent()) agent.braking(true);
                int before = calls.get();
                var step = agent.driveWithReceipt(model, observed, .03125f, config);
                check(step.result().navigation().movement().valid(), "composed journey has an applicable frame");
                var receipt = step.receipt().orElseThrow();
                if (receipt.origin() == DrivenStepOrigin.ACTION_PREDICTION) {
                    ++predictions;
                    check(calls.get() == before + 1, "one predictor call for the native action step");
                    check(
                            receipt.constraint().orElseThrow().equals(stamp),
                            "action stamp selected before cursor advances");
                }
                if (receipt.origin() == DrivenStepOrigin.OBSERVED_ACTION_ACKNOWLEDGEMENT) {
                    ++acknowledgements;
                    check(
                            calls.get() == before
                                    && pending.isPresent()
                                    && agent.pendingAction().isEmpty(),
                            "acknowledgement consumes observation without replaying predictor");
                    check(
                            receipt.constraint().orElseThrow().equals(stamp),
                            "acknowledgement preserves the prepared segment source");
                }
                if (pending.isPresent() && agent.pendingAction().isEmpty() && !interrupt) {
                    ++modelAcknowledgements;
                    check(
                            calls.get() == before && receipt.origin() == DrivenStepOrigin.MODEL,
                            "observed completion integrates the next model segment in the same tick");
                    try (var plan = agent.motionPlan();
                            var leaf = plan.segment(step.result().navigation().segmentIndex())) {
                        check(
                                receipt.constraint()
                                        .equals(leaf.plan().diagnostics().constraintStamp()),
                                "same-tick model receipt identifies the next prepared segment");
                    }
                }
                observed = step.result().movement().next();
            }
            check(
                    agent.status().state() == terminal
                            && predictions > 0
                            && acknowledgements == (interrupt ? 1 : 0)
                            && modelAcknowledgements == (interrupt ? 0 : 1),
                    "action journey preserves final producer semantics: " + agent.status() + " predictions="
                            + predictions + " parkedAcknowledgements=" + acknowledgements + " modelAcknowledgements="
                            + modelAcknowledgements);
            System.out.println("Java_receipt_action reverse=" + reverse + " offset=" + offset + " interrupt="
                    + interrupt + " prediction=" + predictions + " acknowledgement=" + acknowledgements
                    + " model_acknowledgement=" + modelAcknowledgements);
        }
    }

    private static void absentDecoder() {
        try (var arena = Arena.ofConfined()) {
            var value = NativeStructures.structure(arena, NativeAbi.DrivenStepReceipt.SIZE);
            value.set(JAVA_INT, NativeAbi.DrivenStepReceipt.ORIGIN, 99);
            value.set(JAVA_INT, NativeAbi.DrivenStepReceipt.HAS_CONSTRAINT, 1);
            value.set(JAVA_LONG, NativeAbi.DrivenStepReceipt.CONSTRAINT, 7);
            check(NativeDrivenReceipt.read(value).isEmpty(), "absence ignores stale payload, never infers metadata");
            value.set(JAVA_INT, NativeAbi.DrivenStepReceipt.PRESENT, 1);
            boolean rejected = false;
            try {
                NativeDrivenReceipt.read(value);
            } catch (IllegalStateException expected) {
                rejected = true;
            }
            check(rejected, "unknown producer is explicit, never mapped to another mode");
        }
    }

    static void run() {
        absentDecoder();
        var sdk = RGN.loadDefault();
        for (boolean flight : new boolean[] {false, true})
            for (boolean reverse : new boolean[] {false, true})
                for (float offset : new float[] {0, 3}) controllers(sdk, flight, reverse, offset);
        for (boolean reverse : new boolean[] {false, true})
            for (float offset : new float[] {0, 3})
                for (boolean interrupt : new boolean[] {false, true}) actions(sdk, reverse, offset, interrupt);
        System.out.println("Java_receipt_decoder absence=1 unknown=1");
    }

    public static void main(String[] args) {
        NativeAbiLayoutTest.run();
        run();
        JavaDrivenMotionTest.run();
        System.out.println("Java_receipt_legacy=1");
    }
}
