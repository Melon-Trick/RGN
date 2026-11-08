// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import java.util.function.ToLongFunction;
import org.bukkit.Material;
import org.bukkit.attribute.Attribute;
import org.bukkit.entity.Player;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledStep;
import rgn.minecraft.probe.BlockCollision.Axis;
import rgn.minecraft.probe.PlayerGroundMotion.Drive;
import rgn.minecraft.transport.PlayerWire;

/** Pinned Minecraft 26.1.2 integration fixture on uniform dry ground. */
record PlayerJumpPrediction(double groundAcceleration, double airAcceleration, float groundDrag,
                            float airDrag, float verticalDrag, double gravity, float impulse, double deadZone) {
    record Trace(State initial, List<SampledStep> steps, int landingTick, double rise, double gravity) {}

    private record Motion(Vec3 position, long support) {}

    @FunctionalInterface
    private interface TickMotion {
        Motion resolve(Vec3 from, double dx, double dy, int tick);
    }

    static final class Refusal extends IllegalStateException {
        private final Status status;
        private final int tick;

        Refusal(Status status, int tick) {
            super("Jump motion at tick " + tick + ": " + status);
            this.status = status;
            this.tick = tick;
        }

        Status status() { return status; }
        int tick() { return tick; }
    }

    static final class Unreachable extends IllegalStateException {
        private final int tick;

        Unreachable(int tick) {
            super("No admissible support for the jump at tick " + tick);
            this.tick = tick;
        }

        int tick() { return tick; }
    }

    PlayerJumpPrediction {
        if (!positive(groundAcceleration) || !positive(airAcceleration) || !positive(gravity)
            || !positive(impulse) || !positive(deadZone) || !(groundDrag > 0 && groundDrag <= 1)
            || !(airDrag > 0 && airDrag <= 1) || !(verticalDrag > 0 && verticalDrag <= 1)) {
            throw new IllegalArgumentException("Invalid pinned jump physics");
        }
    }

    static Trace capture(Player player, Vec3 initial, PlayerGroundMotion motion, int surfaceCells,
                         int jumpStep, int driveSteps, int steps) {
        var prediction = forPlayer(player, initial, motion, surfaceCells);
        var world = player.getWorld();
        var box = player.getBoundingBox();
        var trace = prediction.trace(initial, jumpStep, driveSteps, steps);
        double travel = trace.steps().getLast().terminal().position().x() - initial.x();
        var footprint = box.clone().expandDirectional(travel, 0, 0);
        var swept = footprint.clone().expandDirectional(0, trace.rise(), 0);
        if (swept.getMinY() < world.getMinHeight() || swept.getMaxY() > world.getMaxHeight()) {
            throw new IllegalStateException("Jump forecast exceeded its world coverage budget");
        }
        // The floor check caps the columns before Paper examines the sweep.
        // C covered columns and V vertical blocks: at most O(C*V) space to
        // query, bounded by the configured column cap and the world's height.
        if (PlayerGroundSurface.slipperiness(world, footprint, surfaceCells).orElse(0)
                != Material.GRASS_BLOCK.getSlipperiness() || world.hasCollisionsIn(swept)) {
            throw new IllegalStateException("Jump forecast requires clear space above its entire support");
        }
        return trace;
    }

    static PlayerJumpPrediction forPlayer(Player player, Vec3 initial, PlayerGroundMotion motion, int surfaceCells) {
        var world = player.getWorld();
        var box = player.getBoundingBox();
        int floor = (int) Math.floor(Math.nextDown(box.getMinY()));
        var material = world.getBlockAt((int) Math.floor(initial.x()), floor, (int) Math.floor(initial.z())).getType();
        if (material != Material.GRASS_BLOCK || player.isSprinting() || player.isGliding()
            || player.isSwimming() || !player.getActivePotionEffects().isEmpty()) {
            throw new IllegalStateException("Unsupported jump fixture body or surface");
        }
        var drive = Drive.load();
        float slipperiness = (float) PlayerGroundSurface.slipperiness(player, motion.maximumStep(), surfaceCells)
            .orElseThrow(() -> new IllegalStateException("Jump requires loaded uniform support"));
        float airSpeed = Float.parseFloat(System.getProperty("rgn.minecraft.player.air-speed"));
        float verticalDrag = Float.parseFloat(System.getProperty("rgn.minecraft.player.vertical-drag"));
        float jumpFactor = Float.parseFloat(System.getProperty("rgn.minecraft.player.jump-factor"));
        return new PlayerJumpPrediction(
            drive.acceleration((float) attribute(player, Attribute.MOVEMENT_SPEED), slipperiness),
            (double) airSpeed * drive.inputScale(), motion.retention(slipperiness), motion.drag(),
            verticalDrag, attribute(player, Attribute.GRAVITY),
            (float) attribute(player, Attribute.JUMP_STRENGTH) * jumpFactor, drive.deadZone());
    }

    // N bounded client ticks: O(N) propagation and retained samples, O(1)
    // propagator state. Publishing the immutable list copies O(N) references.
    // World capture and Paper checks have their own work.
    Trace trace(Vec3 start, int jumpStep, int ticks) {
        return trace(start, jumpStep, ticks, ticks);
    }

    Trace trace(Vec3 start, int jumpStep, int driveSteps, int ticks) {
        return trace(start, jumpStep, driveSteps, ticks, position -> Terrain.SUPPORT);
    }

    Trace trace(Vec3 start, int jumpStep, int driveSteps, int ticks, ToLongFunction<Vec3> floor) {
        return propagate(start, jumpStep, driveSteps, ticks, floor, (from, dx, dy, tick) -> {
            double targetY = from.y() + dy;
            boolean needsSupport = targetY < start.y();
            var end = new Vec3(from.x() + dx, needsSupport ? start.y() : targetY, from.z());
            return new Motion(end, needsSupport ? requireSupport(floor, end, tick) : 0);
        });
    }

    Trace trace(Vec3 start, int jumpStep, int driveSteps, int ticks, Terrain terrain) {
        return propagate(start, jumpStep, driveSteps, ticks, terrain::supportAt,
            (from, dx, dy, tick) -> resolve(terrain, from, dx, dy, tick));
    }

    private Trace propagate(Vec3 start, int jumpStep, int driveSteps, int ticks, ToLongFunction<Vec3> floor,
                            TickMotion movement) {
        if (jumpStep <= 0 || jumpStep >= driveSteps || driveSteps > ticks || ticks > PlayerWire.MAXIMUM_STEPS
            || !Double.isFinite(start.x()) || !Double.isFinite(start.y()) || !Double.isFinite(start.z())) {
            throw new IllegalArgumentException("Invalid jump trace interval");
        }
        var result = new ArrayList<SampledStep>(ticks);
        var initial = state(start, 0, -gravity * verticalDrag, requireSupport(floor, start, 0));
        var before = initial;
        int landing = 0;
        double rise = 0;
        for (int tick = 1; tick <= ticks; ++tick) {
            var position = before.position();
            boolean ground = before.support().isPresent();
            double thrust = tick > driveSteps ? 0 : ground ? groundAcceleration : airAcceleration;
            double vx = filtered(before.velocity().x()) + thrust;
            double vy = tick == jumpStep ? Math.max(impulse, filtered(before.velocity().y()))
                : filtered(before.velocity().y());
            if (!Double.isFinite(position.x() + vx) || !Double.isFinite(position.y() + vy)) {
                throw new IllegalStateException("Jump forecast exceeded its coordinate range");
            }
            var moved = movement.resolve(position, vx, vy, tick);
            var end = moved.position();
            long support = moved.support();
            var next = state(end, vx * (ground ? groundDrag : airDrag),
                verticalVelocity(vy, support != 0), support);
            var low = new Vec3(position.x(), Math.min(position.y(), end.y()), position.z());
            var high = new Vec3(end.x(), Math.max(position.y(), end.y()), end.z());
            result.add(new SampledStep(next, new Bounds(low, high)));
            if (!ground && support != 0) {
                landing = tick;
            }
            rise = Math.max(rise, end.y() - start.y());
            before = next;
        }
        if (landing <= jumpStep || !positive(rise)) {
            throw new Unreachable(ticks);
        }
        return new Trace(initial, List.copyOf(result), landing, rise, gravity);
    }

    double verticalVelocity(double step, boolean supported) {
        return ((supported ? 0 : step) - gravity) * verticalDrag;
    }

    private static Motion resolve(Terrain terrain, Vec3 start, double dx, double dy, int tick) {
        // Both axis queries are bounded by the captured cells. With N capped
        // ticks and C captured cells, worst case O(N*C) work and O(1) scratch.
        long maximum = terrain.cellCount();
        var vertical = BlockCollision.clip(terrain, Axis.VERTICAL, terrain.bodyAt(start, false), dy, maximum);
        if (vertical.status() != Status.READY) {
            throw new Refusal(vertical.status(), tick);
        }
        boolean landed = vertical.distance() != dy;
        if (landed && dy >= 0) {
            throw new Refusal(Status.COLLISION, tick);
        }
        var raised = Axis.VERTICAL.shift(start, vertical.distance());
        var forward = BlockCollision.clip(terrain, Axis.FORWARD, terrain.bodyAt(raised, false), dx, maximum);
        if (forward.status() != Status.READY || forward.distance() != dx) {
            throw new Refusal(forward.status() == Status.READY ? Status.COLLISION : forward.status(), tick);
        }
        var end = Axis.FORWARD.shift(raised, dx);
        var contact = terrain.supportAt(end, maximum);
        if (contact.status() != Status.READY && contact.status() != Status.ABSENT) {
            throw new Refusal(contact.status(), tick);
        }
        if (landed != (contact.id() != 0)) {
            throw new Refusal(Status.REFUSED, tick);
        }
        return new Motion(end, contact.id());
    }

    private static long requireSupport(ToLongFunction<Vec3> floor, Vec3 position, int tick) {
        long support = floor.applyAsLong(position);
        if (support == 0) {
            throw new Unreachable(tick);
        }
        return support;
    }

    double filtered(double velocity) {
        return Math.abs(velocity) < deadZone ? 0 : velocity;
    }

    private static State state(Vec3 position, double vx, double vy, long support) {
        return new State(position, new Vec3(vx, vy, 0),
            support != 0 ? OptionalLong.of(support) : OptionalLong.empty(), 0);
    }

    private static double attribute(Player player, Attribute key) {
        var value = player.getAttribute(key);
        if (value == null) {
            throw new IllegalStateException("Missing jump physics attribute " + key);
        }
        return value.getValue();
    }

    private static boolean positive(double value) {
        return Double.isFinite(value) && value > 0;
    }
}
