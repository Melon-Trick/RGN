// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.OptionalLong;
import org.bukkit.entity.Player;
import org.bukkit.entity.Pose;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;

/** Connects the declared mode sequence to the observed player and one native grant. */
final class PlayerModeProbe {
    enum ModeScenario { ROUND_TRIP, CEILING, NO_CAPABILITY, LOST }
    private enum PhaseKind { TAKEOFF, CRUISE, LAND }
    private static final PhaseKind[] PHASES = PhaseKind.values();
    private static final float YAW = -90;
    private final Player player;
    private final Revision owner;
    private final Terrain terrain;
    private final Bounds clearance;
    private final PlayerModeProgram program;
    private final NativeGroundBatch batch;
    private final double tolerance;
    private final int quiet;
    private final int cruiseDrive;
    private final int observationLag;
    private boolean arming = true;
    private int phase;
    private int observedStep;

    PlayerModeProbe(Player player, Revision owner, Sample sample, PlayerFlight flight, PlayerGroundMotion motion,
                    int quiet, int surfaceCells) {
        this.player = player;
        this.owner = owner;
        this.quiet = quiet;
        int coast = flight.neutralSteps();
        var prediction = flight.prediction(motion.drag());
        tolerance = motion.positionUncertainty();
        int takeoffTicks = Integer.getInteger("rgn.minecraft.player.mode-takeoff-ticks", 0);
        cruiseDrive = Integer.getInteger("rgn.minecraft.player.mode-cruise-drive", 0);
        int maximumLanding = Integer.getInteger("rgn.minecraft.player.mode-maximum-landing", 0);
        observationLag = Integer.getInteger("rgn.minecraft.player.mode-observation-lag", -1);
        double maximumRise = Double.parseDouble(System.getProperty("rgn.minecraft.player.mode-coverage-rise"));
        require(takeoffTicks >= 3 && takeoffTicks <= PlayerWire.MAXIMUM_STEPS - coast
            && maximumLanding > 0 && maximumLanding <= PlayerWire.MAXIMUM_STEPS - quiet && maximumRise > 0
            && Double.isFinite(maximumRise) && observationLag >= 0 && observationLag < quiet,
            "Invalid mode fixture horizon");
        var start = sample.position();
        var trace = prediction.trace(start, true, 0, cruiseDrive, coast);
        double cruiseTarget = trace.steps().getLast().terminal().position().x();
        var shape = Terrain.relative(player.getBoundingBox(), start);
        var low = new Vec3(start.x() - tolerance, start.y(), start.z() - tolerance);
        var high = new Vec3(cruiseTarget + tolerance, start.y() + maximumRise, start.z() + tolerance);
        clearance = Terrain.between(low, high, shape);
        var min = clearance.minimum();
        var max = clearance.maximum();
        var region = new Region((int) Math.floor(min.x()), (int) Math.ceil(max.x()),
            (int) Math.floor(Math.nextDown(min.y())), (int) Math.ceil(max.y()),
            (int) Math.floor(min.z()), (int) Math.ceil(max.z()));
        var world = player.getWorld();
        var floor = world.getBlockAt((int) Math.floor(start.x()), region.floor(), (int) Math.floor(start.z())).getType();
        var snapshot = BlockSnapshot.capture(world, region, floor,
            Integer.getInteger("rgn.minecraft.player.maximum-phase-cells", 0));
        terrain = new Terrain(snapshot, shape, player.getEntityId());
        require(player.getAllowFlight() && !player.isFlying(), "Mode sequence requires flight permission on support");
        var ground = PlayerJumpPrediction.forPlayer(player, start, motion, surfaceCells);
        program = PlayerModeProgram.build(start, ground, prediction, terrain::supportAt,
            takeoffTicks, cruiseDrive, coast, maximumLanding, quiet);
        var source = new Revision(world.getUID().getMostSignificantBits() | 1L, owner.revision());
        var request = program.request(source, new Revision(2, owner.revision()), player.getEntityId(),
            ground.gravity(), tolerance, NativeGroundBatch.limits(3), NativeGroundBatch.traceBytes());
        batch = new NativeGroundBatch(owner, request, PlayerModeProgram.clearance(terrain));
    }

    Order begin() { return arm(batch.begin()); }

    private Order arm(long sequence) {
        return new Order(owner, sequence, quiet, Fixture.ZERO, YAW, 0, 0, 0, false,
            phase == 0 ? Mode.GROUND : Mode.FLIGHT);
    }

    private PlayerModeProgram.Leg leg() {
        return switch (PHASES[phase]) {
            case TAKEOFF -> program.takeoff();
            case CRUISE -> program.cruise();
            case LAND -> program.landing();
        };
    }

    Order next(PlayerWindow window, Sample sample) {
        var leg = leg();
        if (arming) {
            var initial = rest(sample, leg.initial());
            long sequence = batch.advance(initial);
            arming = false;
            return switch (PHASES[phase]) {
                case TAKEOFF -> new Order(owner, sequence, leg.duration(), Fixture.ZERO, YAW, 0, 1, 1,
                    false, Mode.GROUND, leg.modeChangeStep());
                case CRUISE -> new Order(owner, sequence, leg.duration(), new Vec3(1, 0, 0), YAW, 0, 0,
                    cruiseDrive, false, Mode.FLIGHT);
                case LAND -> new Order(owner, sequence, leg.duration(), new Vec3(0, -1, 0), YAW, 0, 0,
                    leg.modeChangeStep(), true, Mode.FLIGHT, leg.modeChangeStep());
            };
        }
        require(window.appliedSteps() == leg.duration() && observedStep == leg.duration(),
            "Missing samples at mode phase end");
        long sequence = batch.transition(rest(sample, leg.terminal()), window.appliedSteps());
        ++phase;
        arming = true;
        observedStep = 0;
        return arm(sequence);
    }

    int expectedActions() {
        return arming ? 0 : switch (PHASES[phase]) {
            case CRUISE -> PlayerWire.FORWARD;
            case LAND -> PlayerWire.DESCEND;
            default -> 0;
        };
    }

    void verify(Sample sample) {
        var point = sample.position();
        var box = player.getBoundingBox();
        var shape = Terrain.relative(box, point);
        // The standing envelope also encloses a crouched reception. Do
        // not change the captured footprint or the position of the feet.
        boolean reception = PHASES[phase] == PhaseKind.LAND;
        boolean allowedShape = terrain.coversShape(shape) || reception && player.getPose() == Pose.SNEAKING
            && contains(terrain.shape(), shape) && shape.minimum().y() == terrain.shape().minimum().y();
        require(allowedShape && contains(clearance, Terrain.relative(box, Fixture.ZERO)),
            "Mode probe left its certified body envelope at " + PHASES[phase] + " pose=" + player.getPose()
                + " shape=" + shape + " point=" + point);
        require(player.getAllowFlight(), "Mode probe lost its flight capability");
        // O(C) freshness reads once per server tick, with C bounded by the
        // capture and constant auxiliary state.
        require(terrain.current(player.getWorld()), "Mode probe terrain changed");
    }

    private static boolean contains(Bounds outer, Bounds inner) {
        return inner.minimum().x() >= outer.minimum().x() && inner.maximum().x() <= outer.maximum().x()
            && inner.minimum().y() >= outer.minimum().y() && inner.maximum().y() <= outer.maximum().y()
            && inner.minimum().z() >= outer.minimum().z() && inner.maximum().z() <= outer.maximum().z();
    }

    void accept(Applied application, Reading reading) {
        var sample = reading.sample();
        long support = terrain.supportAt(sample.position());
        require(Mode.observed(player.isFlying()) == application.endMode() && (support != 0) == reading.clientGroundFlag(),
            "Mode or contact disagreement at " + PHASES[phase] + " tick " + application.step());
        var leg = leg();
        if (arming) {
            require(matches(sample, support, leg.initial()) && near(application.displacement(), Fixture.ZERO),
                "Mode arming moved the player");
            return;
        }
        int step = application.step();
        var expected = leg.at(step);
        var delta = TickJourney.subtract(expected.position(), leg.at(step - 1).position());
        var velocity = application.velocity();
        if (expected.support().isPresent()) {
            velocity = new Vec3(velocity.x(), 0, velocity.z());
        }
        require(near(application.displacement(), delta) && near(velocity, expected.velocity()),
            "Client motion diverged at " + PHASES[phase] + " tick " + step + " expected=" + expected
                + " applied=" + application);
        // At most L+1 already applied poses for a configured lag of L.
        // O(1) scratch, and a pose from a different mode cannot match.
        long hostState = PlayerModeProgram.hostState(application.endMode());
        for (int index = step; index >= Math.max(observedStep, step - observationLag); --index) {
            var candidate = leg.at(index);
            if (candidate.hostState() == hostState && matches(sample, support, candidate)) {
                observedStep = index;
                return;
            }
        }
        throw new IllegalStateException("Paper left the declared " + PHASES[phase] + " trace at tick " + step
            + " observed=" + sample.position() + " expected=" + expected.position());
    }

    boolean resting() { return !arming && PHASES[phase] == PhaseKind.LAND; }
    Revoke release() { return batch.release(); }
    void unresolved() { batch.unresolved(); }

    void loseFinal(Revoke confirmation, Sample sample, int appliedSteps) {
        var leg = program.landing();
        require(resting() && appliedSteps == leg.duration() - 1 && observedStep == appliedSteps,
            "Wrong mode application lost");
        rest(sample, leg.terminal());
        batch.loseFinal(confirmation);
    }

    long completeUnknown(Sample sample) {
        rest(sample, program.landing().terminal());
        return batch.completeUnknown();
    }

    String result(Sample sample) {
        var landing = program.landing();
        require(observedStep == landing.duration(), "Landing lost its terminal observation");
        long work = batch.complete(rest(sample, landing.terminal()), landing.duration());
        var takeoff = program.takeoff();
        var start = takeoff.initial().position();
        double rise = takeoff.at(takeoff.modeChangeStep()).position().y() - start.y();
        return " takeoffTicks=" + takeoff.modeChangeStep() + " rise=" + rise
            + " cruise=" + (sample.position().x() - start.x()) + " landingTicks=" + landing.modeChangeStep()
            + " work=" + work;
    }

    private State rest(Sample sample, State expected) {
        long support = terrain.supportAt(sample.position());
        long mode = PlayerModeProgram.hostState(Mode.observed(player.isFlying()));
        require(mode == expected.hostState() && matches(sample, support, expected), "Missing observed junction at rest");
        return new State(sample.position(), Fixture.ZERO,
            support == 0 ? OptionalLong.empty() : OptionalLong.of(support), mode);
    }

    private boolean matches(Sample sample, long support, State state) {
        return support == state.support().orElse(0) && near(sample.position(), state.position());
    }

    private boolean near(Vec3 actual, Vec3 expected) {
        return TickJourney.length(TickJourney.subtract(actual, expected)) <= tolerance;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
