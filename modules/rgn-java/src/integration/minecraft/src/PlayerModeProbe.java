// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import org.bukkit.entity.Player;
import org.bukkit.entity.Pose;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Mode;
import rgn.minecraft.transport.PlayerWire.Order;

/** Measures the vanilla mode boundaries over a single bounded flat capture. */
final class PlayerModeProbe {
    private enum Leg { ARM, TAKEOFF, HOVER, CRUISE, LAND, REST }
    private static final Leg[] LEGS = Leg.values();
    private static final float YAW = -90;
    private final Player player;
    private final Revision owner;
    private final Terrain terrain;
    private final Bounds clearance;
    private final PlayerFlightPrediction prediction;
    private final Vec3 start;
    private final double cruiseTarget;
    private final double tolerance;
    private final int quiet;
    private final int coast;
    private final int takeoffTicks;
    private final int cruiseDrive;
    private final int maximumLanding;
    private int phase;
    private int landingTicks;
    private double takeoffRise;

    PlayerModeProbe(Player player, Revision owner, Sample sample, PlayerFlight flight, PlayerGroundMotion motion,
                    int quiet) {
        this.player = player;
        this.owner = owner;
        this.quiet = quiet;
        coast = flight.neutralSteps();
        prediction = flight.prediction(motion.drag());
        tolerance = motion.positionUncertainty();
        takeoffTicks = Integer.getInteger("rgn.minecraft.player.mode-takeoff-ticks", 0);
        cruiseDrive = Integer.getInteger("rgn.minecraft.player.mode-cruise-drive", 0);
        maximumLanding = Integer.getInteger("rgn.minecraft.player.mode-maximum-landing", 0);
        double maximumRise = Double.parseDouble(System.getProperty("rgn.minecraft.player.mode-coverage-rise"));
        require(takeoffTicks >= 3 && takeoffTicks <= PlayerWire.MAXIMUM_STEPS && maximumRise > 0
            && Double.isFinite(maximumRise), "Invalid mode fixture horizon");
        start = sample.position();
        var trace = prediction.trace(start, true, 0, cruiseDrive, coast);
        cruiseTarget = trace.steps().getLast().terminal().position().x();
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
        require(player.getAllowFlight() && !player.isFlying() && terrain.supportAt(start) != 0
            && terrain.swept(clearance, terrain.cellCount()).status() == Status.READY,
            "Mode calibration requires flight permission and a clear supported arena");
    }

    Order order(Sample sample) {
        long sequence = phase + 1;
        return switch (LEGS[phase]) {
            case ARM -> new Order(owner, sequence, quiet, Fixture.ZERO, YAW);
            case TAKEOFF -> new Order(owner, sequence, takeoffTicks, Fixture.ZERO, YAW, 0, 1, 1,
                false, Mode.GROUND, Mode.FLIGHT);
            case HOVER -> new Order(owner, sequence, coast, Fixture.ZERO, YAW, 0, 0, 0, false, Mode.FLIGHT);
            case CRUISE -> new Order(owner, sequence, coast, new Vec3(1, 0, 0), YAW, 0, 0, cruiseDrive,
                false, Mode.FLIGHT);
            case LAND -> {
                landingTicks = prediction.landingTick(sample.position().y(), start.y(), maximumLanding);
                yield new Order(owner, sequence, landingTicks, new Vec3(0, -1, 0), YAW, 0, 0, landingTicks,
                    false, Mode.FLIGHT, Mode.GROUND);
            }
            case REST -> new Order(owner, sequence, quiet, Fixture.ZERO, YAW, 0, 0, 0, true);
        };
    }

    int expectedActions() {
        return switch (LEGS[phase]) {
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
        boolean reception = LEGS[phase] == Leg.LAND || LEGS[phase] == Leg.REST;
        boolean allowedShape = terrain.coversShape(shape) || reception && player.getPose() == Pose.SNEAKING
            && contains(terrain.shape(), shape) && shape.minimum().y() == terrain.shape().minimum().y();
        require(allowedShape && contains(clearance, Terrain.relative(box, Fixture.ZERO)),
            "Mode probe left its certified body envelope at " + LEGS[phase] + " pose=" + player.getPose()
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
        boolean grounded = LEGS[phase] == Leg.ARM || LEGS[phase] == Leg.REST
            || LEGS[phase] == Leg.LAND && application.endMode() == Mode.GROUND;
        boolean supported = terrain.supportAt(sample.position()) != 0;
        require(Mode.observed(player.isFlying()) == application.endMode() && grounded == supported
            && grounded == reading.clientGroundFlag(), "Mode or contact disagreement at " + LEGS[phase]
                + " tick " + application.step() + " client=" + application.endMode() + " Paper=" + player.isFlying()
                + " geometry=" + supported + " vanilla=" + reading.clientGroundFlag());
        if (LEGS[phase] == Leg.TAKEOFF && application.endMode() == Mode.FLIGHT) {
            takeoffRise = sample.position().y() - start.y();
        }
    }

    void advance(PlayerWindow window, Sample sample) {
        if (LEGS[phase] == Leg.HOVER || LEGS[phase] == Leg.CRUISE) {
            require(TickJourney.length(window.latestApplication().velocity()) <= tolerance,
                "Mode probe did not settle before the next order");
        }
        if (LEGS[phase] == Leg.CRUISE) {
            require(Math.abs(sample.position().x() - cruiseTarget) <= tolerance,
                "The connected cruise differed from the declared flight motion");
        }
        ++phase;
    }

    boolean resting() { return LEGS[phase] == Leg.REST; }

    String result(Sample sample) {
        var point = sample.position();
        require(takeoffRise > tolerance && landingTicks > 0 && terrain.supportAt(point) != 0
            && Math.abs(point.x() - cruiseTarget) <= tolerance && Math.abs(point.z() - start.z()) <= tolerance
            && !player.isFlying(), "The connected flight did not regain its ground support");
        return " takeoffTicks=" + takeoffTicks + " rise=" + takeoffRise + " cruise=" + (point.x() - start.x())
            + " landingTicks=" + landingTicks;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
