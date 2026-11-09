// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import org.bukkit.Material;
import org.bukkit.block.BlockFace;
import org.bukkit.block.data.Bisected;
import org.bukkit.block.data.type.Slab;
import org.bukkit.block.data.type.Stairs;
import org.bukkit.entity.Player;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.NativePlayerFlight.Scenario;
import rgn.minecraft.probe.PlayerFlightPrediction.Trace;
import rgn.minecraft.transport.PlayerWire;
import rgn.movement.Contact;
import rgn.movement.SampledMovement;
import rgn.movement.State;
import rgn.navigation.search.SampledSearchRequest.Edge;
import rgn.navigation.search.SampledSearchRequest.Node;
import rgn.support.Revision;

import static rgn.minecraft.probe.Fixture.ZERO;

/** Bounded host choices and geometry for the pinned Creative flight fixture. */
record PlayerFlightProgram(List<Leg> legs, List<Node> nodes) {
    record Leg(SampledMovement move, Vec3 direction) {
        State terminal() { return move.steps().getLast().terminal(); }
        int ticks() { return move.steps().size(); }

        int actions() {
            return PlayerWire.actions(direction.x() > 0, false, false, false, direction.y() > 0, direction.y() < 0);
        }
    }

    static PlayerFlightProgram build(PlayerFlightPrediction prediction, Vec3 start, Scenario scenario,
                                     int driveTicks, int ticks, long traceBytes) {
        if (!scenario.searched()) {
            int vertical = scenario.partial() ? 0 : 1;
            var trace = prediction.trace(start, true, vertical, driveTicks, ticks);
            return new PlayerFlightProgram(List.of(leg(1, trace, true, vertical, 0, traceBytes)), List.of());
        }
        var direct = leg(1, prediction.trace(start, true, 0, driveTicks, ticks), true, 0, ticks, traceBytes);
        var climb = leg(2, prediction.trace(start, false, 1, driveTicks, ticks), false, 1, ticks, traceBytes);
        var cross = leg(3, prediction.trace(climb.terminal().position(), true, 0, driveTicks, ticks),
            true, 0, ticks, traceBytes);
        var descend = leg(4, prediction.trace(cross.terminal().position(), false, -1, driveTicks, ticks),
            false, -1, ticks, traceBytes);
        if (!climb.move.initial().equals(direct.move.initial()) || !climb.terminal().equals(cross.move.initial())
            || !cross.terminal().equals(descend.move.initial()) || !descend.terminal().equals(direct.terminal())) {
            throw new IllegalStateException("Flight actions do not meet the same exact canonical states");
        }
        return new PlayerFlightProgram(List.of(direct, climb, cross, descend),
            List.of(new Node(direct.move.initial(), List.of(new Edge(3, 0), new Edge(1, 1))),
                new Node(climb.terminal(), List.of(new Edge(2, 2))),
                new Node(cross.terminal(), List.of(new Edge(3, 3))),
                new Node(direct.terminal(), List.of())));
    }

    VolumeTerrain capture(Player player, Scenario scenario, int cells, int shapeBoxes, double uncertainty) {
        var world = player.getWorld();
        var direct = legs.getFirst();
        var initial = direct.move.initial().position();
        var terminal = direct.terminal().position();
        var shape = Terrain.relative(player.getBoundingBox(), initial);
        // The fixture uses monotone legs. Its upper right corner includes
        // the horizontal leg at the highest altitude. Pad the closed body.
        var far = scenario.searched() ? legs.get(2).terminal().position() : terminal;
        var body = Terrain.between(initial, far, shape);
        var min = body.minimum();
        var max = body.maximum();
        int maxX = scenario.missing() ? floor(terminal.x()) : ceil(max.x() + uncertainty) + 1;
        var region = new Region(floor(min.x() - uncertainty) - 1, maxX,
            floor(min.y() - uncertainty) - 1, ceil(max.y() + uncertainty) + 1,
            floor(min.z() - uncertainty) - 1, ceil(max.z() + uncertainty) + 1);
        region.cellCount(cells);
        if (!region.loaded(world)) {
            throw new IllegalStateException("Flight capture requires loaded chunks");
        }
        if (scenario.partial()) {
            return capturePartial(player, scenario, region, cells, shapeBoxes, initial, terminal, shape, uncertainty);
        }
        if (scenario == Scenario.BLOCKED) {
            placeStone(player, floor(terminal.x()), floor(terminal.y()), floor(terminal.z()));
        } else if (scenario == Scenario.DETOUR || scenario == Scenario.ROUTE_LOST || scenario == Scenario.SEALED) {
            int x = floor(initial.x() + (terminal.x() - initial.x()) / 2);
            int top = scenario == Scenario.SEALED ? region.ceiling() : floor(far.y());
            for (int y = floor(initial.y()); y < top; ++y) {
                for (int z = region.minZ(); z < region.maxZ(); ++z) {
                    placeStone(player, x, y, z);
                }
            }
        }
        var snapshot = BlockSnapshot.capture(world, region, Material.STONE, cells);
        return new VolumeTerrain(snapshot, () -> snapshot.current(world), ZERO, shape, player.getEntityId(), uncertainty);
    }

    private static VolumeTerrain capturePartial(Player player, Scenario scenario, Region region, int cells,
                                                int shapeBoxes, Vec3 initial, Vec3 terminal, Bounds shape,
                                                double uncertainty) {
        var world = player.getWorld();
        int x = floor(initial.x() + (terminal.x() - initial.x()) / 2);
        int y = floor(initial.y()) - (scenario == Scenario.SLAB_PASS ? 1 : 0);
        int z = floor(initial.z());
        var slabBlock = world.getBlockAt(x, y, z);
        var stairBlock = world.getBlockAt(x, y, region.minZ());
        if (!slabBlock.getType().isAir() || !stairBlock.getType().isAir() || z == region.minZ()) {
            throw new IllegalStateException("Partial block scene requires two separate air cells");
        }
        slabBlock.setType(Material.STONE_SLAB, false);
        var slab = (Slab) slabBlock.getBlockData();
        slab.setType(Slab.Type.BOTTOM);
        slabBlock.setBlockData(slab, false);
        stairBlock.setType(Material.STONE_STAIRS, false);
        var stairs = (Stairs) stairBlock.getBlockData();
        stairs.setFacing(BlockFace.NORTH);
        stairs.setHalf(Bisected.Half.BOTTOM);
        stairs.setShape(Stairs.Shape.STRAIGHT);
        stairBlock.setBlockData(stairs, false);
        var snapshot = BlockSnapshot.captureVolume(world, region, Material.STONE, cells, shapeBoxes);
        if (!snapshot.partial(x, y, z).equals(List.of(new Bounds(ZERO, new Vec3(1, .5, 1))))
            || snapshot.partial(x, y, region.minZ()).size() < 2) {
            throw new IllegalStateException("Paper slab and stairs did not expose block-local collision boxes");
        }
        return new VolumeTerrain(snapshot, () -> snapshot.current(world), ZERO, shape, player.getEntityId(), uncertainty);
    }

    private static Leg leg(long id, Trace trace, boolean forward, int vertical, double cost, long bytes) {
        return new Leg(new SampledMovement(new Revision(id, 1), trace.initial(), trace.steps(), Contact.ENDPOINT_SUPPORT,
            cost, 0, bytes), new Vec3(forward ? 1 : 0, vertical, 0));
    }

    private static void placeStone(Player player, int x, int y, int z) {
        var block = player.getWorld().getBlockAt(x, y, z);
        if (!block.getType().isAir()) {
            throw new IllegalStateException("Flight obstruction must be placed in air");
        }
        block.setType(Material.STONE, false);
    }

    private static int floor(double coordinate) { return (int) Math.floor(coordinate); }
    private static int ceil(double coordinate) { return (int) Math.ceil(coordinate); }
}
