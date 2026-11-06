// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.util.BoundingBox;
import rgn.GroundExecution.Observation;
import rgn.GroundPlanner;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Vec3;
import rgn.GroundSequenceRequest;
import rgn.GroundSequenceRequest.SampledMove;
import rgn.GroundSequenceRequest.SampledStep;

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
        exerciseSampledJump(planner);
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

    private static void exerciseSampledJump(GroundPlanner planner) {
        var support = OptionalLong.of(Terrain.SUPPORT);
        var initial = new State(Fixture.START, Fixture.ZERO, support, 0);
        var landing = new State(Fixture.GOAL, Fixture.ZERO, support, 0);
        var apex = new State(new Vec3(8.5, 81.25, 8.5), new Vec3(2, 0, 0), OptionalLong.empty(), 0);
        var steps = List.of(new SampledStep(apex, new Bounds(initial.position(), apex.position())),
            new SampledStep(landing, new Bounds(new Vec3(8.5, 80, 8.5), new Vec3(10.5, 81.25, 8.5))));
        var move = new SampledMove(new Revision(3, 1), initial, steps, Contact.TAKEOFF_AND_LANDING, 0, 0, 4096);
        var request = new GroundSequenceRequest(new Revision(1, 1), new Revision(2, 1), BODY, new Vec3(0, -.08, 0),
            initial, landing, List.of(), List.of(move), List.of(new GroundSequenceRequest.Phase(0, landing, 2)),
            new GroundSequenceRequest.Settings(0, 0, 0, 2),
            new GroundSequenceRequest.Limits(4096, 8192, 1, 1, 4096, 4096, 4096, 4096));
        var shape = shapeAtStart(.75);
        try (var plan = planner.prepare(request, slab(Barrier.OPEN, shape))) {
            require(plan.phase(0).orElseThrow().terminal().equals(landing), "native sampled landing prepared");
        }
        var roof = slab(Barrier.OVERHANG, shape);
        require(sweep(roof, Fixture.START, Fixture.GOAL) == Status.READY, "roof clears the ground passage");
        try (var plan = planner.prepare(request, roof)) {
            throw new AssertionError("Prepared obstructed sampled sweep: " + plan.report());
        } catch (PlanningException error) {
            require(error.report().status() == Status.COLLISION, "native sampled arc intersects the roof");
        }
        System.out.println("PASS native sampled body sweep reaches support and refuses an overhead obstruction");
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
