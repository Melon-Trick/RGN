// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.attribute.Attribute;
import org.bukkit.entity.Player;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest.SampledStep;
import rgn.minecraft.probe.PlayerGroundMotion.Drive;
import rgn.minecraft.transport.PlayerWire;

/** Pinned Minecraft 26.1.2 integration fixture on uniform dry ground. */
record PlayerJumpPrediction(double groundAcceleration, double airAcceleration, float groundDrag,
                            float airDrag, float verticalDrag, double gravity, float impulse, double deadZone) {
    record Trace(State initial, List<SampledStep> steps, int landingTick, double rise, double gravity) {}

    PlayerJumpPrediction {
        if (!positive(groundAcceleration) || !positive(airAcceleration) || !positive(gravity)
            || !positive(impulse) || !positive(deadZone) || !(groundDrag > 0 && groundDrag <= 1)
            || !(airDrag > 0 && airDrag <= 1) || !(verticalDrag > 0 && verticalDrag <= 1)) {
            throw new IllegalArgumentException("Invalid pinned jump physics");
        }
    }

    static Trace capture(Player player, Vec3 initial, PlayerGroundMotion motion, int surfaceCells,
                         int jumpStep, int driveSteps, int steps) {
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
        var prediction = new PlayerJumpPrediction(
            drive.acceleration((float) attribute(player, Attribute.MOVEMENT_SPEED), slipperiness),
            (double) airSpeed * drive.inputScale(), motion.retention(slipperiness), motion.drag(),
            verticalDrag, attribute(player, Attribute.GRAVITY),
            (float) attribute(player, Attribute.JUMP_STRENGTH) * jumpFactor, drive.deadZone());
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
        if (PlayerGroundSurface.slipperiness(world, footprint, surfaceCells).orElse(0) != slipperiness
            || world.hasCollisionsIn(swept)) {
            throw new IllegalStateException("Jump forecast requires clear space above its entire support");
        }
        return trace;
    }

    // N bounded client ticks: O(N) propagation and retained samples, O(1)
    // propagator state. Publishing the immutable list copies O(N) references.
    // World capture and Paper checks have their own work.
    Trace trace(Vec3 start, int jumpStep, int ticks) {
        return trace(start, jumpStep, ticks, ticks);
    }

    Trace trace(Vec3 start, int jumpStep, int driveSteps, int ticks) {
        if (jumpStep <= 0 || jumpStep >= driveSteps || driveSteps > ticks || ticks > PlayerWire.MAXIMUM_STEPS
            || !Double.isFinite(start.x()) || !Double.isFinite(start.y()) || !Double.isFinite(start.z())) {
            throw new IllegalArgumentException("Invalid jump trace interval");
        }
        var result = new ArrayList<SampledStep>(ticks);
        var initial = state(start, 0, -gravity * verticalDrag, true);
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
            double targetY = position.y() + vy;
            boolean supported = targetY < start.y();
            var end = new Vec3(position.x() + vx, supported ? start.y() : targetY, position.z());
            if (!Double.isFinite(end.x()) || !Double.isFinite(targetY)) {
                throw new IllegalStateException("Jump forecast exceeded its coordinate range");
            }
            var next = state(end, vx * (ground ? groundDrag : airDrag),
                ((supported ? 0 : vy) - gravity) * verticalDrag, supported);
            var low = new Vec3(position.x(), Math.min(position.y(), end.y()), position.z());
            var high = new Vec3(end.x(), Math.max(position.y(), end.y()), end.z());
            result.add(new SampledStep(next, new Bounds(low, high)));
            if (!ground && supported) {
                landing = tick;
            }
            rise = Math.max(rise, end.y() - start.y());
            before = next;
        }
        if (landing <= jumpStep || !positive(rise)) {
            throw new IllegalStateException("Jump forecast never returned to support in the order");
        }
        return new Trace(initial, List.copyOf(result), landing, rise, gravity);
    }

    private double filtered(double velocity) {
        return Math.abs(velocity) < deadZone ? 0 : velocity;
    }

    private static State state(Vec3 position, double vx, double vy, boolean supported) {
        return new State(position, new Vec3(vx, vy, 0),
            supported ? OptionalLong.of(Terrain.SUPPORT) : OptionalLong.empty(), 0);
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
