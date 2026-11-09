// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import org.bukkit.attribute.Attribute;
import org.bukkit.entity.Player;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** Drives one prepared tick, then observes native interruption on the same authority. */
final class NativePlayerPhase {
    record Result(long work, double dx, double velocity) {}
    record Lost(long sequence, double dx) {}
    private static final Vec3 REST = new Vec3(0, 0, 0);
    private static final Vec3 FORWARD = new Vec3(1, 0, 0);
    private static final float YAW = -90;
    private static final double STEP = 1;

    private final Player player;
    private final PlayerGroundMotion motion;
    private final Terrain terrain;
    private final Revision owner;
    private final NavigationPlan plan;
    private final MovementExecution execution;
    private final int quietTicks;
    private Observation observed;
    private Command pending;
    private Reading armed;
    private int neutralClientTicks;
    private long motionSequence;
    private Vec3 brakePosition;

    NativePlayerPhase(Player player, Reading first, Revision owner, PlayerGroundMotion motion,
                      PlayerGroundMotion.Drive drive, double accelerationLimit, int quietTicks) {
        this.player = player;
        this.motion = motion;
        this.owner = owner;
        this.quietTicks = quietTicks;
        var position = first.sample().position();
        float slipperiness = (float) first.slipperiness().orElseThrow();
        float retention = motion.retention(slipperiness);
        var attribute = player.getAttribute(Attribute.MOVEMENT_SPEED);
        double acceleration = drive.acceleration((float) attribute.getValue(), slipperiness);
        require(acceleration > motion.positionUncertainty() && acceleration < motion.maximumStep()
            && retention > 0 && retention < 1
            && motion.maximumStep() * Math.pow(retention, quietTicks - 1) < drive.deadZone(),
            "Native phase is outside the verified ground drive bounds");

        var shape = Terrain.relative(player.getBoundingBox(), position);
        // Bounds include the prepared second step and the largest neutral coast.
        // The captured grid is bounded before Terrain allocates any snapshot.
        double reach = 2 * motion.maximumStep() + motion.maximumStep() / (1 - retention);
        var box = player.getBoundingBox().expand(reach, 0, reach);
        var region = new Region((int) Math.floor(box.getMinX()), (int) Math.ceil(box.getMaxX()),
            (int) Math.floor(Math.nextDown(box.getMinY())), (int) Math.ceil(box.getMaxY()),
            (int) Math.floor(box.getMinZ()), (int) Math.ceil(box.getMaxZ()));
        long work = Long.getLong("rgn.minecraft.player.phase-work", 0);
        long bytes = Long.getLong("rgn.minecraft.player.phase-bytes", 0);
        var limits = new PreparationLimits(work, bytes, 1, 2, bytes, bytes, bytes, bytes);
        int cells = Integer.getInteger("rgn.minecraft.player.maximum-phase-cells", 0);
        long width = (long) region.maxX() - region.minX();
        long height = (long) region.ceiling() - region.floor();
        long depth = (long) region.maxZ() - region.minZ();
        require(width > 0 && height > 0 && depth > 0 && width <= cells / height / depth,
            "Native phase ground snapshot exceeds its fixture budget");
        var world = player.getWorld();
        var material = world.getBlockAt((int) Math.floor(position.x()), region.floor(),
            (int) Math.floor(position.z())).getType();
        terrain = Terrain.capture(world, region, material, shape, player.getEntityId());
        double uncertainty = motion.positionUncertainty();
        var low = new Vec3(position.x() - uncertainty, position.y(), position.z() - uncertainty);
        var high = new Vec3(position.x() + motion.maximumStep() / (1 - retention) + uncertainty,
            position.y(), position.z() + uncertainty);
        var brake = terrain.swept(Terrain.between(low, high, terrain.shape()), terrain.cellCount());

        var source = new Revision(world.getUID().getMostSignificantBits() | 1L, owner.revision());
        var initial = state(position, REST);
        var firstEnd = predicted(initial, acceleration, retention);
        var secondEnd = predicted(firstEnd, acceleration, retention);
        var model = new CubicMovement(new Revision(1, 1), motion.maximumStep(), accelerationLimit,
            motion.maximumStep(), STEP, 0, 0, 1, 0, 0, MovementMetric.SPATIAL,
            Contact.CONTINUOUS_SUPPORT, EndpointSupport.REQUIRED);
        var phases = List.of(new MovementSequenceRequest.Phase(0, firstEnd, STEP),
            new MovementSequenceRequest.Phase(0, secondEnd, STEP));
        var request = new MovementSequenceRequest(source, new Revision(2, owner.revision()),
            player.getEntityId(), new Vec3(0, -Double.parseDouble(System.getProperty("rgn.minecraft.player.gravity")), 0),
            initial, secondEnd, List.of(model), phases,
            new PreparationSettings(motion.positionUncertainty(), motion.positionUncertainty(), 0, STEP),
            limits);
        try {
            var planner = MovementPreparation.load(Path.of(System.getProperty("rgn.minecraft.native")));
            plan = planner.prepare(request, terrain);
        } catch (IOException error) {
            throw new IllegalStateException("Cannot load the native player probe", error);
        }
        try {
            require(brake.status() == Status.READY, "The native phase has no validated forward braking envelope");
            execution = plan.admit(owner);
        } catch (RuntimeException | Error error) {
            plan.close();
            throw error;
        }
        observed = new Observation(player.getEntityId(), source, 1, 0, initial, Optional.empty());
    }

    Order begin() {
        propose(CommandKind.BEGIN);
        return new Order(owner, pending.sequence(), quietTicks, REST, YAW);
    }

    void observeArming(Reading reading) {
        requireBody(reading.sample());
        require(reading.sample().position().equals(observed.state().position()),
            "Player moved during neutral admission");
    }

    Order drive(Reading reading, Sample tickEnd) {
        require(reading.sample().position().equals(observed.state().position())
            && tickEnd.position().equals(reading.sample().position()) && reading.slipperiness().isPresent(),
            "Player drifted during neutral admission");
        armed = reading;
        acknowledge(state(reading.sample().position(), REST), 0, Optional.of(owner), Event.BEGAN);
        propose(CommandKind.ADVANCE);
        require(pending.phaseFinal() && !pending.releasesAtPhaseEnd() && pending.end() == STEP,
            "Expected a full tick with authority retained");
        motionSequence = pending.sequence();
        return new Order(owner, motionSequence, 1, FORWARD, YAW);
    }

    boolean advancing() {
        return pending != null && pending.kind() == CommandKind.ADVANCE;
    }

    Revoke advance(Applied applied, Reading reading) {
        requireBody(reading.sample());
        require(motion.corroborated(armed, reading, applied.displacement()),
            "Native advance has an ambiguous physical sample");
        var velocity = motion.estimate(armed, reading).orElseThrow();
        var point = reading.sample().position();
        var clearance = terrain.swept(Terrain.between(observed.state().position(), point, terrain.shape()),
            terrain.cellCount());
        require(clearance.status() == Status.READY && terrain.current(player.getWorld()),
            "The observed movement left the validated ground");
        acknowledge(state(point, velocity.velocity()), pending.end(), Optional.of(owner), Event.ADVANCED);
        brakePosition = point;
        execution.requestInterruption();
        propose(CommandKind.INTERRUPT);
        return new Revoke(owner, motionSequence);
    }

    Revoke loseAdvance(Sample sample) {
        require(advancing() && sample.position().x() - armed.sample().position().x() > motion.positionUncertainty(),
            "The missing advance has no observed displacement");
        brakePosition = armed.sample().position();
        observeBrake(sample);
        var report = unknownReceipt();
        require(report.authority() == Authority.UNKNOWN && report.phase() == Phase.AWAITING_RECEIPT
            && report.issue() == Issue.OUTCOME_UNKNOWN && report.pendingSequence() == motionSequence
            && execution.propose(observed, STEP).command().isEmpty(),
            "The lost advance did not retain its native authority: " + report);
        return new Revoke(owner, motionSequence);
    }

    void clientTick(boolean neutral) {
        neutralClientTicks = neutral ? Math.min(quietTicks, neutralClientTicks + 1) : 0;
    }

    boolean resting() { return neutralClientTicks >= quietTicks; }

    void observeBrake(Sample sample) {
        requireBody(sample);
        require(terrain.current(player.getWorld()), "Ground changed during native braking");
        var clearance = terrain.swept(Terrain.between(brakePosition, sample.position(), terrain.shape()),
            terrain.cellCount());
        require(clearance.status() == Status.READY, "The observed brake left the validated ground");
        brakePosition = sample.position();
    }

    private void requireBody(Sample sample) {
        require(terrain.coversShape(Terrain.relative(player.getBoundingBox(), sample.position())),
            "Player body changed during the native phase");
    }

    Result complete(Sample stop) {
        require(resting() && terrain.current(player.getWorld()), "Ground stop is missing live observations");
        double dx = observed.state().position().x() - armed.sample().position().x();
        double velocity = observed.state().velocity().x();
        acknowledge(state(stop.position(), REST), observed.time() + neutralClientTicks,
            Optional.empty(), Event.INTERRUPTED);
        long work = execution.report().work();
        plan.close();
        return new Result(work, dx, velocity);
    }

    Lost completeUnknown(Sample stop) {
        var report = execution.report();
        require(resting() && report.authority() == Authority.UNKNOWN && report.pendingSequence() == motionSequence
            && report.arrival().isEmpty(), "The physical stop must preserve the unknown native outcome");
        try {
            plan.close();
        } catch (PlanningException error) {
            if (error.report().status() != Status.AUTHORITY_UNRESOLVED) {
                throw error;
            }
            return new Lost(motionSequence, stop.position().x() - armed.sample().position().x());
        }
        throw new IllegalStateException("Native plan destroyed while its command was unresolved");
    }

    void unresolved() {
        if (pending != null) {
            unknownReceipt();
        } else if (execution.report().authority() == Authority.FREE) {
            plan.close();
        } else {
            execution.requestInterruption();
        }
    }

    private MovementExecution.Report unknownReceipt() {
        return execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.UNKNOWN,
            Issue.NONE, Status.READY, Optional.empty()));
    }

    private void propose(CommandKind kind) {
        require(kind == CommandKind.INTERRUPT || terrain.current(player.getWorld()),
            "Ground changed before native publication");
        pending = execution.propose(observed, STEP).command().orElseThrow();
        require(pending.kind() == kind, "Unexpected native player command: " + pending.kind());
    }

    private void acknowledge(State state, double time, Optional<Revision> ownerAfter, Event expected) {
        var next = new Observation(observed.body(), observed.source(), observed.version() + 1,
            time, state, ownerAfter);
        var result = execution.acknowledge(new Receipt(owner, pending.sequence(), Disposition.APPLIED,
            Issue.NONE, Status.READY, Optional.of(next)));
        pending = null;
        require(result.event() == expected, "Native player receipt rejected: " + result + ", observed=" + state);
        observed = next;
    }

    private static State predicted(State before, double acceleration, float retention) {
        double displacement = before.velocity().x() + acceleration;
        var position = before.position();
        return state(new Vec3(position.x() + displacement, position.y(), position.z()),
            new Vec3(displacement * retention, 0, 0));
    }

    private static State state(Vec3 position, Vec3 velocity) {
        return new State(position, velocity, OptionalLong.of(Terrain.SUPPORT), 0);
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
