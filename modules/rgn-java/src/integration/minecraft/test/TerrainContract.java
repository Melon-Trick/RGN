// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.nio.file.Path;
import java.util.Arrays;
import java.util.Optional;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.util.BoundingBox;
import rgn.GroundExecution.Observation;
import rgn.GroundPlanner;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;

final class TerrainContract {
    static final Bounds SHAPE = shapeAtStart(1.975);
    static final long BODY = 41;

    private enum Barrier { OPEN, WALL, OVERHANG }

    private TerrainContract() {}

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        exercise(planner, slab(), Status.READY);
        exercise(planner, slab(Barrier.WALL, SHAPE), Status.NO_PATH);
        exerciseOverhang(planner);
        var terrain = slab();
        var region = Fixture.REGION;
        var outside = Terrain.between(Fixture.START,
            new Vec3(region.maxX(), Fixture.START.y(), Fixture.START.z()), terrain.shape());
        require(terrain.swept(outside, region.area()).status() == Status.MISSING_DATA,
            "sweep leaves loaded domain");
        var local = Terrain.between(Fixture.START, Fixture.GOAL, terrain.shape());
        require(terrain.swept(local, 0).status() == Status.WORK_LIMIT, "bounded work");
        require(terrain.coversShape(SHAPE) && !terrain.coversShape(
            new Bounds(SHAPE.minimum(), new Vec3(.26, SHAPE.maximum().y(), .25))), "body envelope");
        require(terrain.triangles().size() == region.area() * 2, "captured floor faces");
        System.out.println("PASS fixture terrain geometry, body clearance, coverage and work");
        TickContract.run(planner);
    }

    private static void exerciseOverhang(GroundPlanner planner) {
        var tall = slab(Barrier.OVERHANG, SHAPE);
        var shortBody = slab(Barrier.OVERHANG, shapeAtStart(.75));
        var start = Fixture.START;
        var goal = Fixture.GOAL;
        require(sweep(tall, start, start) == Status.READY && sweep(tall, goal, goal) == Status.READY,
            "both endpoints clear the tall body");
        require(sweep(tall, start, goal) == Status.COLLISION
            && sweep(shortBody, start, goal) == Status.READY, "full sweep depends on body height");
        exercise(planner, tall, Status.NO_PATH);
        exercise(planner, shortBody, Status.READY);
        System.out.println("PASS host bounding box height changes Ground planning under the same overhang");
    }

    private static Status sweep(Terrain terrain, Vec3 start, Vec3 goal) {
        return terrain.swept(Terrain.between(start, goal, terrain.shape()), terrain.cellCount()).status();
    }

    private static Bounds shapeAtStart(double height) {
        var start = Fixture.START;
        var box = new BoundingBox(start.x() - .25, start.y(), start.z() - .25,
            start.x() + .25, start.y() + height, start.z() + .25);
        return Terrain.relative(box, start);
    }

    private static void exercise(GroundPlanner planner, Terrain terrain, Status expected) {
        var observed = new Observation(BODY, new Revision(1, 1), 1, 0,
            new State(Fixture.START, Fixture.ZERO, OptionalLong.of(Terrain.SUPPORT), 0), Optional.empty());
        try (var plan = planner.open(Fixture.request(terrain, observed), terrain)) {
            for (int slice = 0; slice < 128 && plan.report().status() == Status.PLANNING; ++slice) {
                plan.advance(32);
            }
            require(plan.report().status() == expected && terrain.validationCalls() > 0,
                "fixture planning " + plan.report());
            if (expected == Status.READY) {
                require(plan.report().phases() > 0
                    && plan.phase(plan.report().phases() - 1).orElseThrow().terminal().position()
                        .equals(Fixture.GOAL),
                    "path from captured floor: " + plan.report());
            }
            System.out.println(plan.report());
        }
    }

    static Terrain slab() {
        return slab(Barrier.OPEN, SHAPE);
    }

    private static Terrain slab(Barrier barrier, Bounds shape) {
        var region = Fixture.REGION;
        var cells = new boolean[region.area() * (region.ceiling() - region.floor())];
        Arrays.fill(cells, 0, region.area(), true);
        if (barrier != Barrier.OPEN) {
            int strip = (8 - region.minX()) * (region.maxZ() - region.minZ());
            int firstLayer = barrier == Barrier.WALL ? 1 : 2;
            for (int layer = firstLayer; layer <= 2; ++layer) {
                int index = layer * region.area() + strip;
                Arrays.fill(cells, index, index + region.maxZ() - region.minZ(), true);
            }
        }
        var terrain = Terrain.fromSnapshot(region, Material.STONE, shape, BODY, cells);
        Arrays.fill(cells, false);
        return terrain;
    }

    private static void require(boolean condition, String label) {
        if (!condition) {
            throw new AssertionError(label);
        }
    }
}
