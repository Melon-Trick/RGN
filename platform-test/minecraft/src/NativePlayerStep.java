// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.attribute.Attribute;
import org.bukkit.block.Block;
import org.bukkit.block.BlockFace;
import org.bukkit.block.data.Bisected;
import org.bukkit.block.data.type.Slab;
import org.bukkit.block.data.type.Stairs;
import org.bukkit.entity.Player;
import org.bukkit.util.BoundingBox;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.PlayerWindow.Reading;
import rgn.minecraft.probe.PlayerWindow.Sample;
import rgn.minecraft.transport.PlayerWire.Applied;
import rgn.minecraft.transport.PlayerWire.Order;
import rgn.minecraft.transport.PlayerWire.Revoke;
import rgn.movement.Contact;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationSettings;
import rgn.support.Revision;
import rgn.support.Status;

/** Qualifies a rising input and neutral tail against the pinned connected player. */
final class NativePlayerStep {
    enum StepScenario {
        SLAB(Material.STONE_SLAB, Status.READY),
        STAIR(Material.STONE_STAIRS, Status.READY),
        CEILING(Material.STONE_SLAB, Status.COLLISION),
        LIMITED(Material.STONE_SLAB, Status.REFUSED),
        PROFILE_LOW(Material.STONE_SLAB, Status.READY),
        PROFILE_TALL(Material.STONE_SLAB, Status.COLLISION),
        PROFILE_CHANGED(Material.STONE_SLAB, Status.READY);

        final Material material;
        final Status status;

        StepScenario(Material material, Status status) {
            this.material = material;
            this.status = status;
        }

        boolean profile() { return this == PROFILE_LOW || this == PROFILE_TALL || this == PROFILE_CHANGED; }
    }

    private static final Vec3 FORWARD = new Vec3(1, 0, 0);
    private static final float YAW = -90;
    private final Player player;
    private final Revision owner;
    private final Terrain terrain;
    private final PlayerStepPrediction.Trace trace;
    private final NativeGroundBatch batch;
    private final double tolerance;
    private final double maximumRise;
    private final int observationLag;
    private int compared;
    private int observedStep;
    private int deferred;

    static void place(Player player, StepScenario scenario, PlayerGroundMotion.Drive drive, PlayerGroundMotion motion,
                      double edgeFraction, int ceilingHeight) {
        var box = player.getBoundingBox();
        var world = player.getWorld();
        int x = (int) Math.ceil(box.getMaxX());
        int y = (int) Math.floor(box.getMinY());
        int z = (int) Math.floor(box.getCenterZ());
        var floor = world.getBlockAt(x - 1, y - 1, z).getType();
        var obstacle = world.getBlockAt(x, y, z);
        require(obstacle.getType().isAir() && edgeFraction > 0 && edgeFraction < 1
            && floor.getSlipperiness() == scenario.material.getSlipperiness(), "Invalid rising step fixture");
        placeTread(obstacle, scenario.material);
        if (scenario == StepScenario.CEILING || scenario.profile()) {
            int ceilingY = scenario.profile() ? Math.addExact(y, ceilingHeight) : (int) Math.ceil(box.getMaxY());
            var ceiling = world.getBlockAt(x - 1, ceilingY, z);
            require(ceiling.getType().isAir(), "The step ceiling requires an empty cell");
            ceiling.setType(scenario.profile() ? Material.STONE : floor, false);
        } else if (scenario == StepScenario.LIMITED) {
            double limit = Double.parseDouble(System.getProperty("rgn.minecraft.player.step-limited-height"));
            var capability = player.getAttribute(Attribute.STEP_HEIGHT);
            require(capability != null && Double.isFinite(limit) && limit >= 0 && limit < capability.getValue(),
                "Invalid reduced step height");
            capability.setBaseValue(limit);
            require(capability.getValue() == limit, "The effective step height did not change");
        }
        var position = player.getLocation();
        double acceleration = drive.acceleration((float) attribute(player, Attribute.MOVEMENT_SPEED),
            floor.getSlipperiness());
        position.setX(x - (box.getMaxX() - position.getX()) - edgeFraction * acceleration);
        position.setYaw(YAW);
        require(player.teleport(position), "Cannot place player before the rising step probe");
        if (scenario.profile()) {
            // Keep the comparison on inert full blocks. Grass under the
            // roof or the slab can change to dirt while the client arms.
            require(floor.getSlipperiness() == Material.STONE.getSlipperiness(), "Profile floor changed traction");
            double reach = acceleration / (1 - motion.retention(floor.getSlipperiness()));
            var region = region(player.getBoundingBox(), reach, motion.positionUncertainty());
            region.cellCount(maximumCells());
            for (int column = region.minX(); column < region.maxX(); ++column) {
                for (int row = region.minZ(); row < region.maxZ(); ++row) {
                    world.getBlockAt(column, region.floor(), row).setType(Material.STONE, false);
                }
            }
        }
        require(!world.hasCollisionsIn(player.getBoundingBox()), "The step departure intersects a block");
    }

    private static void placeTread(Block block, Material material) {
        block.setType(material, false);
        var data = block.getBlockData();
        if (data instanceof Slab slab) {
            slab.setType(Slab.Type.BOTTOM);
        } else if (data instanceof Stairs stairs) {
            stairs.setFacing(BlockFace.EAST);
            stairs.setHalf(Bisected.Half.BOTTOM);
            stairs.setShape(Stairs.Shape.STRAIGHT);
        } else {
            throw new IllegalStateException("Unexpected step block data");
        }
        block.setBlockData(data, false);
    }

    NativePlayerStep(Player player, Revision owner, Sample start, PlayerGroundMotion motion,
                     PlayerGroundMotion.Drive drive, int ticks) {
        this.player = player;
        this.owner = owner;
        tolerance = motion.positionUncertainty();
        observationLag = Integer.getInteger("rgn.minecraft.player.step-observation-lag", -1);
        require(observationLag >= 0 && observationLag < ticks, "Invalid step observation lag");
        var position = start.position();
        var box = player.getBoundingBox();
        var world = player.getWorld();
        int x = (int) Math.ceil(box.getMaxX());
        int y = (int) Math.floor(position.y());
        int z = (int) Math.floor(position.z());
        var floor = world.getBlockAt(x - 1, y - 1, z).getType();
        double acceleration = drive.acceleration((float) attribute(player, Attribute.MOVEMENT_SPEED),
            floor.getSlipperiness());
        float retention = motion.retention(floor.getSlipperiness());
        maximumRise = (float) attribute(player, Attribute.STEP_HEIGHT);
        // The coast is bounded above by the geometric series before the
        // dead zone. Capture once before admission, under cell and box limits.
        double reach = acceleration / (1 - retention);
        var region = region(box, reach, tolerance);
        var snapshot = BlockSnapshot.captureVolume(world, region, floor, maximumCells(),
            Integer.getInteger("rgn.minecraft.player.step-shape-boxes", 0));
        var boxes = snapshot.partial(x, y, z);
        // The declared manoeuvre targets the lower exposed tread. Derive
        // its height from the bounded shape and let the shared proof check
        // the footprint and the higher components over the entire trace.
        double top = boxes.stream().mapToDouble(part -> part.maximum().y()).min().orElseThrow();
        terrain = new Terrain(snapshot, Terrain.relative(box, position), player.getEntityId());
        trace = PlayerStepPrediction.trace(terrain, position, y + top,
            acceleration, retention, drive.deadZone(), ticks);
        var initial = trace.initial();
        var last = trace.steps().getLast().terminal();
        var move = new SampledMovement(new Revision(1, 1), initial, trace.steps(), Contact.TAKEOFF_AND_LANDING,
            0, 0, NativeGroundBatch.traceBytes());
        var source = new Revision(world.getUID().getMostSignificantBits() | 1L, owner.revision());
        var request = new MovementSequenceRequest(source, new Revision(2, owner.revision()), player.getEntityId(),
            new Vec3(0, -attribute(player, Attribute.GRAVITY), 0), initial, last, List.of(), List.of(move),
            List.of(new MovementSequenceRequest.Phase(0, last, ticks)),
            new PreparationSettings(tolerance, tolerance, 0, ticks), NativeGroundBatch.limits());
        batch = new NativeGroundBatch(owner, request, new SampledGroundStep(terrain, move, maximumRise));
    }

    private static Region region(BoundingBox box, double reach, double tolerance) {
        return new Region((int) Math.floor(box.getMinX() - tolerance),
            (int) Math.ceil(box.getMaxX() + reach + tolerance), (int) Math.floor(Math.nextDown(box.getMinY())),
            (int) Math.ceil(box.getMaxY() + 1),
            (int) Math.floor(box.getMinZ() - tolerance), (int) Math.ceil(box.getMaxZ() + tolerance));
    }

    private static int maximumCells() {
        return Integer.getInteger("rgn.minecraft.player.maximum-phase-cells", 0);
    }

    Order begin(int ticks) {
        require(bodyCurrent(trace.initial().position()), "Step body changed before the native begin");
        return new Order(owner, batch.begin(), ticks, Fixture.ZERO, YAW);
    }

    void rejectChangedBody(Sample sample) {
        require(sample.position().equals(trace.initial().position()) && !bodyCurrent(sample.position())
            && terrain.current(player.getWorld()) && !player.getWorld().hasCollisionsIn(player.getBoundingBox()),
            "Body-change fixture did not safely invalidate the prepared step");
        batch.cancelUnstarted();
    }

    void observeArming(Reading reading) {
        require(reading.clientGroundFlag() && reading.sample().position().equals(trace.initial().position()),
            "Player was not settled during step admission");
        observeSupport(reading.sample(), trace.initial());
    }

    Order drive(Sample sample) {
        require(sample.position().equals(trace.initial().position()), "Player moved before step admission");
        long sequence = batch.advance(rest(sample, trace.initial()));
        return new Order(owner, sequence, trace.steps().size(), FORWARD, YAW, 0, 0, 1, true);
    }

    void compare(Applied applied, Reading reading) {
        var before = compared == 0 ? trace.initial() : trace.steps().get(compared - 1).terminal();
        var expected = trace.steps().get(compared).terminal();
        var delta = TickJourney.subtract(expected.position(), before.position());
        require(reading.clientGroundFlag()
            && TickJourney.length(TickJourney.subtract(applied.displacement(), delta)) <= tolerance
            && TickJourney.horizontal(TickJourney.subtract(applied.velocity(), expected.velocity())) <= tolerance,
            "Client step diagnostics disagree with the admitted tick " + applied.step()
                + " expected displacement=" + delta + " applied=" + applied);
        ++compared;
        var sample = reading.sample();
        long support = observeSupport(sample);
        // O(L+1) pose comparisons and O(1) scratch for configured lag L.
        // Only already applied poses on the reception support can match.
        for (int step = compared; step >= Math.max(1, Math.max(observedStep, compared - observationLag)); --step) {
            if (matches(sample, support, trace.steps().get(step - 1).terminal())) {
                observedStep = step;
                if (step < compared) {
                    ++deferred;
                }
                return;
            }
        }
        throw new IllegalStateException("Paper left the bounded step trace at tick " + compared + ": "
            + sample.position() + " expected=" + expected.position() + " support=" + support);
    }

    Revoke release() { return batch.release(); }

    long complete(Sample sample) {
        require(compared == trace.steps().size(), "Missing sampled step evidence");
        return batch.complete(rest(sample, trace.steps().getLast().terminal()), compared);
    }

    int compared() { return compared; }
    int deferred() { return deferred; }
    double rise() { return trace.steps().getFirst().terminal().position().y() - trace.initial().position().y(); }
    double maximumRise() { return maximumRise; }
    void unresolved() { batch.unresolved(); }

    private State rest(Sample sample, State expected) {
        return new State(sample.position(), Fixture.ZERO, OptionalLong.of(observeSupport(sample, expected)),
            expected.hostState());
    }

    private long observeSupport(Sample sample, State expected) {
        long support = observeSupport(sample);
        require(matches(sample, support, expected), "Step rest differs from its admitted support or position: "
            + sample.position() + " expected=" + expected.position() + " support=" + support);
        return support;
    }

    private boolean matches(Sample sample, long support, State expected) {
        return support == expected.support().orElseThrow()
            && TickJourney.length(TickJourney.subtract(sample.position(), expected.position())) <= tolerance;
    }

    private long observeSupport(Sample sample) {
        var box = player.getBoundingBox();
        var support = terrain.supportAt(Terrain.relative(box, Fixture.ZERO), terrain.cellCount());
        require(terrain.current(player.getWorld()), "Step terrain changed after capture");
        var shape = Terrain.relative(box, sample.position());
        require(terrain.coversShape(shape), "Step body changed after capture: admitted=" + terrain.shape()
            + " observed=" + shape + " pose=" + player.getPose());
        require((float) attribute(player, Attribute.STEP_HEIGHT) == maximumRise,
            "Step height capability changed after capture");
        require(support.status() == Status.READY, "Step lost its observed support: " + support);
        return support.id();
    }

    private boolean bodyCurrent(Vec3 position) {
        return terrain.coversShape(Terrain.relative(player.getBoundingBox(), position));
    }

    private static double attribute(Player player, Attribute attribute) {
        var value = player.getAttribute(attribute);
        require(value != null && Double.isFinite(value.getValue()), "Missing player attribute " + attribute);
        return value.getValue();
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new IllegalStateException(message);
        }
    }
}
