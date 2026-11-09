// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import org.bukkit.Material;
import org.bukkit.World;
import org.bukkit.block.Block;
import org.bukkit.block.data.type.Slab;
import org.bukkit.block.data.type.Stairs;
import org.bukkit.util.BoundingBox;
import org.bukkit.util.VoxelShape;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockCollision.Axis;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost;
import rgn.support.Revision;
import rgn.support.Status;

final class TerrainContract {
    static final Bounds SHAPE = shapeAtStart(1.975);
    static final long BODY = 41;

    private enum Barrier { OPEN, WALL, OVERHANG }

    private TerrainContract() {}

    public static void main(String[] args) throws Exception {
        var planner = GroundPlanner.load(Path.of(args[0]));
        var preparation = MovementPreparation.load(Path.of(args[0]));
        exercise(planner, slab(), Status.READY);
        exercise(planner, slab(Barrier.WALL, SHAPE), Status.NO_PATH);
        exerciseOverhang(planner);
        exerciseSampledJump(preparation);
        exerciseGap(preparation);
        exerciseHeight(preparation);
        exerciseCapture();
        exerciseVolumeCapture();
        exercisePartialCapture();
        exercisePartialStep(preparation);
        exerciseStepProfiles(preparation);
        exercisePlayerModes(preparation);
        FlightTraceContract.run(preparation);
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

    private static void exercisePlayerModes(MovementPreparation planner) {
        var terrain = slab();
        var start = new Vec3(6.5, 80, 8.5);
        var air = new PlayerFlightPrediction(.1F, .98F, .91F, .003);
        var ground = new PlayerJumpPrediction(.098, .0196, .546F, .91F, .98F, .08, .42F, .003);
        var program = PlayerModeProgram.build(start, ground, air, terrain::supportAt, 4, 4, 80, 24, 24);
        var limits = new PreparationLimits(4096, 98304, 3, 3, 4096, 4096, 4096, 4096);
        var request = program.request(new Revision(1, 1), new Revision(2, 1), BODY, ground.gravity(), .0004,
            limits, 16384);
        try (var unexpected = planner.prepare(request, PlayerModeProgram.clearance(slab(Barrier.OVERHANG, SHAPE)))) {
            throw new AssertionError("Mixed trajectory unexpectedly admitted through an overhang");
        } catch (PlanningException error) {
            require(error.report().status() == Status.COLLISION, "mixed clearance refusal: " + error.report());
        }
        var batch = new NativeGroundBatch(planner, new Revision(3, 1), request, PlayerModeProgram.clearance(terrain));
        require(batch.begin() == 1 && batch.advance(program.takeoff().initial()) == 2
            && batch.transition(program.takeoff().terminal(), program.takeoff().duration()) == 3
            && batch.advance(program.cruise().initial()) == 4
            && batch.transition(program.cruise().terminal(), program.cruise().duration()) == 5
            && batch.advance(program.landing().initial()) == 6
            && batch.complete(program.landing().terminal(), program.landing().duration()) > 0,
            "one authority completes both physical mode junctions");
        System.out.println("PASS three sampled mode phases, one authority and mixed clearance refusal");
    }

    private static void exerciseVolumeCapture() {
        var region = new Region(20, 22, 80, 82, -2, 0);
        var cells = new boolean[region.cellCount(8)];
        cells[2] = true;
        var snapshot = BlockSnapshot.copy(region, Material.STONE, cells);
        cells[2] = false;
        var origin = new Vec3(20, 80, -2);
        var terrain = new VolumeTerrain(snapshot, () -> true, origin, SHAPE, BODY, Fixture.POSITION_ERROR);
        var free = new Bounds(new Vec3(.25, .25, .25), new Vec3(.75, .75, .75));
        var touch = new Bounds(free.minimum(), new Vec3(1, .75, .75));
        var solid = new Bounds(new Vec3(1.25, .25, .25), new Vec3(1.75, .75, .75));
        var missing = new Bounds(new Vec3(-.25, .25, .25), free.maximum());
        require(terrain.classify(free, 1).equals(new Classification(Status.READY, VolumeHost.Region.FREE, 1))
            && terrain.classify(solid, 1).equals(new Classification(Status.READY, VolumeHost.Region.BLOCKED, 1)),
            "local cells use the shared immutable capture");
        require(terrain.swept(touch, 2).status() == Status.COLLISION
            && terrain.swept(missing, 8).status() == Status.MISSING_DATA
            && terrain.swept(free, 0).status() == Status.WORK_LIMIT, "closed contact, coverage and grant");
        System.out.println("PASS Volume local capture, contact, coverage and work");
    }

    private static void exercisePartialCapture() {
        var region = new Region(20, 21, 80, 81, -2, -1);
        var boxes = new ArrayList<>(List.of(new BoundingBox(0, 0, 0, 1, .5, 1),
            new BoundingBox(0, .5, 0, 1, 1, .5)));
        var shape = stub(VoxelShape.class, (self, method, args) -> switch (method.getName()) {
            case "getBoundingBoxes" -> boxes;
            default -> throw new AssertionError(method);
        });
        var data = stub(Stairs.class, (self, method, args) -> switch (method.getName()) {
            case "isWaterlogged" -> false;
            default -> throw new AssertionError(method);
        });
        var block = stub(Block.class, (self, method, args) -> switch (method.getName()) {
            case "getType" -> Material.STONE_STAIRS;
            case "getBlockData" -> data;
            case "getCollisionShape" -> shape;
            default -> throw new AssertionError(method);
        });
        var loaded = new boolean[] {true};
        var reads = new int[1];
        var world = stub(World.class, (self, method, args) -> switch (method.getName()) {
            case "getMinHeight" -> 0;
            case "getMaxHeight" -> 256;
            case "isChunkLoaded" -> loaded[0];
            case "getBlockAt" -> {
                ++reads[0];
                require(args[0].equals(20) && args[1].equals(80) && args[2].equals(-2), "translated capture");
                yield block;
            }
            default -> throw new AssertionError(method);
        });
        expectCaptureRefusal(world, region, 0, 2, Status.MEMORY_LIMIT);
        require(reads[0] == 0, "cell grant checked before Paper reads");
        expectCaptureRefusal(world, region, 1, 1, Status.MEMORY_LIMIT);
        var snapshot = BlockSnapshot.captureVolume(world, region, Material.STONE, 1, 2);
        var terrain = new VolumeTerrain(snapshot, () -> snapshot.current(world), new Vec3(20, 80, -2),
            SHAPE, BODY, Fixture.POSITION_ERROR);
        var gap = new Bounds(new Vec3(.25, .625, .625), new Vec3(.75, .875, .875));
        var solid = new Bounds(new Vec3(.25, .625, .125), new Vec3(.75, .875, .375));
        var face = new Bounds(new Vec3(.25, .5, .625), gap.maximum());
        require(terrain.classify(gap, 3).equals(new Classification(Status.READY, VolumeHost.Region.FREE, 3))
            && terrain.swept(gap, 2).status() == Status.WORK_LIMIT
            && terrain.swept(solid, 3).status() == Status.COLLISION,
            "component gap, occupied step and per-box work");
        require(terrain.swept(face, 3).status() == Status.COLLISION
            && terrain.sweptAtContact(face, 3).status() == Status.READY,
            "closed sweep and authorized contact use different face rules");
        require(terrain.current(), "unchanged partial shape");
        boxes.set(1, new BoundingBox(0, .5, .5, 1, 1, 1));
        require(!terrain.current() && terrain.swept(gap, 3).status() == Status.READY,
            "same material changed shape without changing the immutable capture");
        boxes.set(1, new BoundingBox(0, .5, .5, 1, 1.5, 1));
        expectCaptureRefusal(world, region, 1, 2, Status.UNSUPPORTED);
        loaded[0] = false;
        int before = reads[0];
        expectCaptureRefusal(world, region, 1, 2, Status.MISSING_DATA);
        require(!terrain.current() && reads[0] == before, "unloaded shape is not queried");
        System.out.println("PASS partial Volume boxes, translated gap, closed faces, freshness and quotas");
    }

    private static void expectCaptureRefusal(World world, Region region, int cells, int boxes, Status expected) {
        try {
            BlockSnapshot.captureVolume(world, region, Material.STONE, cells, boxes);
            throw new AssertionError("Unexpected partial capture");
        } catch (BlockSnapshot.CaptureFailure error) {
            require(error.status == expected, "expected " + expected + ", got " + error.status);
        }
    }

    private static void exercisePartialStep(MovementPreparation planner) {
        var region = new Region(20, 24, 79, 84, -3, 0);
        var hitbox = new Bounds(new Vec3(-.125, 0, -.125), new Vec3(.125, 1, .125));
        var start = new Vec3(20.75, 80, -1.25);
        var end = new Vec3(21.125, 80.5, -1.25);
        var world = stepWorld(false, false);
        var snapshot = BlockSnapshot.captureVolume(world, region, Material.STONE, 64, 3);
        var terrain = new Terrain(snapshot, hitbox, BODY);
        long floor = terrain.supportAt(start);
        long slab = terrain.supportAt(end);
        var lowStair = new Vec3(22.5, 80.5, -1.25);
        var highStair = new Vec3(22.5, 81, -1.75);
        require(floor != 0 && slab > snapshot.cellCount() && terrain.supportAt(lowStair) > slab
            && terrain.supportAt(highStair) > terrain.supportAt(lowStair), "fractional and full-height partial supports");
        require(terrain.supportAt(end, 1).status() == Status.WORK_LIMIT
            && terrain.supportAt(new Vec3(21.125, 80.25, -1.25), 16).status() == Status.ABSENT,
            "partial contacts consume the grant and require exact height");
        require(terrain.sample(0, end, 16).status() == Status.UNSUPPORTED,
            "partial support never projects to the flat mesh floor");
        var initial = new State(start, Fixture.ZERO, OptionalLong.of(floor), 0);
        var terminal = new State(end, Fixture.ZERO, OptionalLong.of(slab), 0);
        var move = new SampledMovement(new Revision(3, 1), initial,
            List.of(new SampledMovementStep(terminal, new Bounds(start, end))), Contact.TAKEOFF_AND_LANDING, 0, 0, 4096);
        preparePartialStep(planner, terrain, move, .6, Status.READY);
        preparePartialStep(planner, terrain, move, .49, Status.REFUSED);
        var rising = new State(end, new Vec3(.125, 0, 0), terminal.support(), 0);
        var rest = new State(new Vec3(21.25, 80.5, -1.25), Fixture.ZERO, terminal.support(), 0);
        var lift = new SampledMovementStep(rising, new Bounds(start, end));
        var coast = new SampledMovementStep(rest, new Bounds(end, rest.position()));
        var trace = new SampledMovement(move.model(), initial, List.of(lift, coast), move.contact(), 0, 0, 4096);
        preparePartialStep(planner, terrain, trace, .6, Status.READY);
        var wrongContact = new State(rest.position(), Fixture.ZERO, OptionalLong.of(floor), 0);
        var lostSupport = new SampledMovement(move.model(), initial,
            List.of(lift, new SampledMovementStep(wrongContact, coast.sweep())), move.contact(), 0, 0, 4096);
        preparePartialStep(planner, terrain, lostSupport, .6, Status.REFUSED);
        var stillMoving = new SampledMovement(move.model(), initial, List.of(lift), move.contact(), 0, 0, 4096);
        preparePartialStep(planner, terrain, stillMoving, .6, Status.REFUSED);
        var prediction = PlayerStepPrediction.trace(terrain, start, end.y(), .375, .25F, .025, 5);
        require(prediction.initial().equals(initial) && prediction.steps().getFirst().terminal().position().equals(end)
            && prediction.steps().getLast().terminal().velocity().equals(Fixture.ZERO)
            && prediction.steps().getLast().terminal().position().x() > end.x(),
            "one rising impulse retains coast before neutral rest");
        var ceiling = BlockSnapshot.captureVolume(stepWorld(true, false), region, Material.STONE, 64, 4);
        preparePartialStep(planner, new Terrain(ceiling, hitbox, BODY), move, .6, Status.COLLISION);
        require(terrain.current(world) && !terrain.current(stepWorld(true, false))
            && !terrain.current(stepWorld(false, true)), "a change to ceiling or tread geometry invalidates the capture");
        var separateSlabs = BlockSnapshot.captureVolume(stepWorld(false, true), region, Material.STONE, 64, 4);
        var ambiguous = new Terrain(separateSlabs, hitbox, BODY);
        require(ambiguous.supportAt(new Vec3(22, 80.5, -1.25), 16).status() == Status.REFUSED,
            "two independent coplanar components do not invent one support identity");
        var outside = new Terrain(snapshot, new Bounds(hitbox.minimum(), new Vec3(3, 1, .125)), BODY);
        preparePartialStep(planner, outside, move, .6, Status.MISSING_DATA);
        System.out.println("PASS partial Ground support, staircase heights, native step, clearance and ambiguity");
    }

    private static World stepWorld(boolean ceiling, boolean separateSlabs) {
        return stepWorld(ceiling ? 81 : -1, separateSlabs);
    }

    private static void exerciseStepProfiles(MovementPreparation planner) {
        var region = new Region(20, 24, 79, 84, -3, 0);
        var snapshot = BlockSnapshot.captureVolume(stepWorld(82, false), region, Material.STONE, 64, 4);
        var small = new Terrain(snapshot,
            new Bounds(new Vec3(-.225, 0, -.225), new Vec3(.225, 1.35, .225)), BODY);
        var ordinary = new Terrain(snapshot,
            new Bounds(new Vec3(-.3, 0, -.3), new Vec3(.3, 1.8, .3)), BODY);
        var start = new Vec3(20.65, 80, -1.5);
        var end = new Vec3(21.025, 80.5, -1.5);
        var initial = new State(start, Fixture.ZERO, OptionalLong.of(small.supportAt(start)), 0);
        var terminal = new State(end, Fixture.ZERO, OptionalLong.of(small.supportAt(end)), 0);
        var move = new SampledMovement(new Revision(3, 1), initial,
            List.of(new SampledMovementStep(terminal, new Bounds(start, end))), Contact.TAKEOFF_AND_LANDING, 0, 0, 4096);
        require(initial.support().orElseThrow() == ordinary.supportAt(start)
            && terminal.support().orElseThrow() == ordinary.supportAt(end)
            && !small.coversShape(ordinary.shape()), "same supports with distinct body envelopes");
        preparePartialStep(planner, small, move, .6, Status.READY);
        preparePartialStep(planner, ordinary, move, .6, Status.COLLISION);
        System.out.println("PASS two body profiles share the captured step and differ on headroom");
    }

    private static World stepWorld(int ceilingY, boolean separateSlabs) {
        var slabData = stub(Slab.class, (self, method, args) -> switch (method.getName()) {
            case "isWaterlogged" -> false;
            default -> throw new AssertionError(method);
        });
        var stairsData = stub(Stairs.class, (self, method, args) -> switch (method.getName()) {
            case "isWaterlogged" -> false;
            default -> throw new AssertionError(method);
        });
        var bottom = new BoundingBox(0, 0, 0, 1, .5, 1);
        var floor = mockBlock(Material.STONE, null, List.of(new BoundingBox(0, 0, 0, 1, 1, 1)));
        var air = mockBlock(Material.AIR, null, List.of());
        var slab = mockBlock(Material.STONE_SLAB, slabData, List.of(bottom));
        var stair = mockBlock(Material.STONE_STAIRS, stairsData,
            List.of(bottom, new BoundingBox(0, .5, 0, 1, 1, .5)));
        return stub(World.class, (self, method, args) -> switch (method.getName()) {
            case "getMinHeight" -> 0;
            case "getMaxHeight" -> 256;
            case "isChunkLoaded" -> true;
            case "getBlockAt" -> {
                int x = (int) args[0], y = (int) args[1], z = (int) args[2];
                if (y == 79 || y == ceilingY && x == 20 && z == -2) {
                    yield floor;
                }
                if (y == 80 && z == -2) {
                    if (x == 21 || separateSlabs && x == 22) {
                        yield slab;
                    }
                    if (x == 22) {
                        yield stair;
                    }
                }
                yield air;
            }
            default -> throw new AssertionError(method);
        });
    }

    private static Block mockBlock(Material material, Object data, List<BoundingBox> boxes) {
        var shape = stub(VoxelShape.class, (self, method, args) -> switch (method.getName()) {
            case "getBoundingBoxes" -> boxes;
            default -> throw new AssertionError(method);
        });
        return stub(Block.class, (self, method, args) -> switch (method.getName()) {
            case "getType" -> material;
            case "getBlockData" -> data;
            case "getCollisionShape" -> shape;
            default -> throw new AssertionError(method);
        });
    }

    private static void preparePartialStep(MovementPreparation planner, Terrain terrain, SampledMovement move, double rise,
                                           Status expected) {
        var end = move.steps().getLast().terminal();
        int duration = move.steps().size();
        var request = new MovementSequenceRequest(new Revision(1, 1), new Revision(2, 1), BODY, Fixture.ZERO,
            move.initial(), end, List.of(), List.of(move), List.of(new MovementSequenceRequest.Phase(0, end, duration)),
            new PreparationSettings(0, 0, 0, duration),
            new PreparationLimits(256, 8192, 1, 1, 4096, 4096, 4096, 4096));
        try (var plan = planner.prepare(request, new SampledGroundStep(terrain, move, rise))) {
            require(expected == Status.READY && plan.phase(0).orElseThrow().terminal().equals(end),
                "partial Ground step admission");
            var owner = new Revision(4, 1);
            var execution = plan.admit(owner);
            var start = new Observation(BODY, request.world(), 1, 0, move.initial(), Optional.empty());
            var begin = execution.propose(start, duration).command().orElseThrow();
            var held = new Observation(BODY, request.world(), 2, 0, move.initial(), Optional.of(owner));
            require(begin.kind() == CommandKind.BEGIN && execution.acknowledge(new Receipt(owner, begin.sequence(),
                Disposition.APPLIED, Issue.NONE, Status.READY, Optional.of(held))).event() == Event.BEGAN,
                "partial step begins from an observed support");
            var advance = execution.propose(held, duration).command().orElseThrow();
            var settled = new Observation(BODY, request.world(), 3, duration, end, Optional.empty());
            require(advance.kind() == CommandKind.ADVANCE && advance.finalAdvance()
                && execution.acknowledge(new Receipt(owner, advance.sequence(), Disposition.APPLIED,
                    Issue.NONE, Status.READY, Optional.of(settled))).arrival().orElseThrow().equals(settled),
                "partial step ends on its observed fractional support");
        } catch (PlanningException error) {
            require(error.report().status() == expected, "partial Ground step refusal: " + error.report());
        }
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

    private static void exerciseSampledJump(MovementPreparation planner) {
        var support = OptionalLong.of(Terrain.SUPPORT);
        var initial = new State(Fixture.START, Fixture.ZERO, support, 0);
        var landing = new State(Fixture.GOAL, Fixture.ZERO, support, 0);
        var apex = new State(new Vec3(8.5, 81.25, 8.5), new Vec3(2, 0, 0), OptionalLong.empty(), 0);
        var steps = List.of(new SampledMovementStep(apex, new Bounds(initial.position(), apex.position())),
            new SampledMovementStep(landing, new Bounds(new Vec3(8.5, 80, 8.5), new Vec3(10.5, 81.25, 8.5))));
        var move = new SampledMovement(new Revision(3, 1), initial, steps, Contact.TAKEOFF_AND_LANDING, 0, 0, 4096);
        var shape = shapeAtStart(.75);
        exerciseSampled(planner, slab(Barrier.OPEN, shape), move, Status.READY);
        var roof = slab(Barrier.OVERHANG, shape);
        require(sweep(roof, Fixture.START, Fixture.GOAL) == Status.READY, "roof clears the ground passage");
        exerciseSampled(planner, roof, move, Status.COLLISION);
        System.out.println("PASS native sampled body sweep reaches support and refuses an overhead obstruction");
    }

    private static void exerciseGap(MovementPreparation planner) {
        var model = new PlayerJumpPrediction(.098, .0196, .546F, .91F, .98F, .08, .42F, .003);
        var terrain = gap(7, false);
        var trace = model.trace(Fixture.START, 7, 24, 48, terrain::supportAt);
        require(trace.equals(model.trace(Fixture.START, 7, 24, 48, terrain)),
            "ordered collision resolution reproduces the coplanar forecast");
        long first = trace.initial().support().orElseThrow();
        long second = trace.steps().get(trace.landingTick() - 1).terminal().support().orElseThrow();
        require(first != second && gap(7, false).supportAt(trace.steps().getLast().terminal().position()) == second,
            "separate supports have repeatable identities within the captured region");
        require(trace.steps().stream().map(SampledMovementStep::terminal).anyMatch(state -> state.support().isEmpty()
            && state.position().x() > 6.25 && state.position().x() < 6.75 && state.position().y() > Fixture.START.y()),
            "the whole footprint crosses the empty strip while airborne");
        require(terrain.supportAt(new Vec3(6.5, Fixture.START.y(), Fixture.START.z()), 4).status() == Status.ABSENT
            && terrain.supportAt(new Vec3(1, Fixture.START.y(), Fixture.START.z()), 4).status() == Status.MISSING_DATA
            && terrain.supportAt(Fixture.START, 0).status() == Status.WORK_LIMIT,
            "missing capture and exhausted work are distinct from absence of support");
        var move = new SampledMovement(new Revision(3, 1), trace.initial(), trace.steps(),
            Contact.TAKEOFF_AND_LANDING, 0, 0, 8192);
        exerciseSampled(planner, terrain, move, Status.READY);
        exerciseSampled(planner, gap(7, true), move, Status.COLLISION);
        var corrupt = new ArrayList<>(trace.steps());
        var sample = corrupt.getFirst();
        var state = sample.terminal();
        corrupt.set(0, new SampledMovementStep(new State(state.position(), state.velocity(), OptionalLong.of(second),
            state.hostState()), sample.sweep()));
        var falseContact = new SampledMovement(move.model(), move.initial(), corrupt, move.contact(), 0, 0, 8192);
        exerciseSampled(planner, terrain, falseContact, Status.REFUSED);
        var last = trace.steps().getLast().terminal();
        var phase = new MovementPhase(move.initial(), last, move.model(), move.steps().size(), move.cost(), move.contact());
        var range = new Bounds(Fixture.START, new Vec3(last.position().x(), Fixture.START.y() + trace.rise(),
            Fixture.START.z()));
        require(new SampledGround(terrain, move).validate(BODY, phase, range, 1).status() == Status.WORK_LIMIT,
            "intermediate support checks consume the supplied grant");
        var tooWide = gap(9, false);
        exerciseSampled(planner, tooWide, move, Status.REFUSED);
        try {
            model.trace(Fixture.START, 7, 24, 48, tooWide::supportAt);
            throw new AssertionError("Accepted a landing beyond the reachable platform");
        } catch (PlayerJumpPrediction.Unreachable expected) {
            require(expected.tick() == trace.landingTick(), "failed at the descending contact tick");
        }
        System.out.println("PASS distinct supports, airborne gap, wrong contact, obstruction, coverage and work");
    }

    private static void exerciseHeight(MovementPreparation planner) {
        var model = new PlayerJumpPrediction(.098, .0196, .546F, .91F, .98F, .08, .42F, .003);
        var upper = height(1, false, 7);
        var beforeEdge = new Vec3(6.4, 80, 8.5);
        var raised = Axis.VERTICAL.shift(beforeEdge, 1);
        require(BlockCollision.clip(upper, Axis.FORWARD, upper.bodyAt(beforeEdge, false), .75, 64).distance() < .75
            && BlockCollision.clip(upper, Axis.VERTICAL, upper.bodyAt(beforeEdge, false), 1, 64).distance() == 1
            && BlockCollision.clip(upper, Axis.FORWARD, upper.bodyAt(raised, false), .75, 64).distance() == .75,
            "Y-first motion clears a side face that X-first motion would hit");
        for (int offset : new int[] {1, -1}) {
            var terrain = height(offset, false, 7);
            var trace = model.trace(Fixture.START, 7, 24, 48, terrain);
            var landing = trace.steps().get(trace.landingTick() - 1).terminal();
            require(landing.position().y() == Fixture.START.y() + offset
                && landing.support().isPresent() && !landing.support().equals(trace.initial().support()),
                "vertical clipping resolves the real reception surface");
            require(trace.steps().get(trace.landingTick() - 2).terminal().support().isEmpty(),
                "the body was airborne immediately before receiving support");
            var move = new SampledMovement(new Revision(3, 1), trace.initial(), trace.steps(),
                Contact.TAKEOFF_AND_LANDING, 0, 0, 8192);
            exerciseSampled(planner, terrain, move, Status.READY);
            if (offset > 0) {
                exerciseSampled(planner, height(offset, true, 7), move, Status.COLLISION);
            }
        }
        refusesHeight(model, height(1, true, 7), Status.COLLISION);
        var outsideReach = height(-1, false, 12);
        refusesHeight(model, outsideReach, Status.MISSING_DATA);
        try {
            model.trace(Fixture.START, 7, 20, 20, outsideReach);
            throw new AssertionError("Accepted an unsupported arrival within the covered interval");
        } catch (PlayerJumpPrediction.Unreachable expected) {
            require(expected.tick() == 20, "the covered trace ended without support");
        }
        System.out.println("PASS higher and lower landings, ordered body sweeps, side collision and missing coverage");
    }

    private static void refusesHeight(PlayerJumpPrediction model, Terrain terrain, Status expected) {
        try {
            model.trace(Fixture.START, 7, 24, 48, terrain);
            throw new AssertionError("Unexpectedly forecast a valid landing");
        } catch (PlayerJumpPrediction.Refusal error) {
            require(error.status() == expected && error.tick() > 7, "refused during the physical jump: " + error);
        }
    }

    private static Terrain height(int offset, boolean blocked, int reception) {
        var region = new Region(2, 14, 78, 84, 3, 13);
        var cells = new boolean[region.cellCount(1024)];
        fillPlatform(cells, region, 79, region.minX(), 6);
        fillPlatform(cells, region, 79 + offset, reception, region.maxX());
        if (blocked) {
            fillPlatform(cells, region, 80 + offset, reception, reception + 1);
        }
        return Terrain.fromSnapshot(region, Material.STONE, SHAPE, BODY, cells);
    }

    private static void fillPlatform(boolean[] cells, Region region, int y, int start, int end) {
        int layer = (y - region.floor()) * region.area();
        int depth = region.maxZ() - region.minZ();
        Arrays.fill(cells, layer + (start - region.minX()) * depth, layer + (end - region.minX()) * depth, true);
    }

    private static void exerciseSampled(MovementPreparation planner, Terrain terrain, SampledMovement move, Status expected) {
        var landing = move.steps().getLast().terminal();
        int duration = move.steps().size();
        var request = new MovementSequenceRequest(new Revision(1, 1), new Revision(2, 1), BODY, new Vec3(0, -.08, 0),
            move.initial(), landing, List.of(), List.of(move),
            List.of(new MovementSequenceRequest.Phase(0, landing, duration)),
            new PreparationSettings(0, 0, 0, duration),
            new PreparationLimits(4096, 32768, 1, 1, 4096, 4096, 4096, 4096));
        try (var plan = planner.prepare(request, new SampledGround(terrain, move))) {
            require(expected == Status.READY && plan.phase(0).orElseThrow().terminal().equals(landing),
                "native sampled landing: " + plan.report());
        } catch (PlanningException error) {
            require(error.report().status() == expected, "native sampled refusal: " + error.report());
        }
    }

    private static Terrain gap(int secondStart, boolean obstructed) {
        var region = Fixture.REGION;
        int depth = region.maxZ() - region.minZ();
        var cells = new boolean[region.cellCount(1024)];
        Arrays.fill(cells, 0, (6 - region.minX()) * depth, true);
        Arrays.fill(cells, (secondStart - region.minX()) * depth, region.area(), true);
        if (obstructed) {
            int landing = (secondStart - region.minX()) * depth + (int) Fixture.START.z() - region.minZ();
            cells[region.area() + landing] = true;
        }
        return Terrain.fromSnapshot(region, Material.STONE, SHAPE, BODY, cells);
    }

    private static void exerciseCapture() {
        var region = new Region(0, 2, 79, 80, 0, 1);
        var shape = stub(VoxelShape.class, (self, method, args) -> switch (method.getName()) {
            case "getBoundingBoxes" -> List.of(new BoundingBox(0, 0, 0, 1, 1, 1));
            default -> throw new AssertionError(method);
        });
        var floor = new Material[] {Material.STONE, Material.STONE};
        var loaded = new boolean[] {true};
        var reads = new int[1];
        var world = stub(World.class, (self, method, args) -> switch (method.getName()) {
            case "getMinHeight" -> 0;
            case "getMaxHeight" -> 256;
            case "isChunkLoaded" -> loaded[0];
            case "getBlockAt" -> {
                ++reads[0];
                int x = (int) args[0];
                yield stub(Block.class, (block, query, position) -> switch (query.getName()) {
                    case "getType" -> floor[x];
                    case "getCollisionShape" -> shape;
                    default -> throw new AssertionError(query);
                });
            }
            default -> throw new AssertionError(method);
        });
        try {
            Terrain.capture(world, region, Material.STONE, SHAPE, BODY, 1);
            throw new AssertionError("Capture exceeded its cell limit");
        } catch (IllegalArgumentException expected) {
            require(reads[0] == 0, "quota checked before reading blocks");
        }
        var terrain = Terrain.capture(world, region, Material.STONE, SHAPE, BODY, 2);
        require(reads[0] == 2 && terrain.current(world), "captured the loaded region at the exact limit");
        floor[1] = Material.DIRT;
        require(!terrain.current(world), "a changed floor invalidates the capture");
        loaded[0] = false;
        int priorReads = reads[0];
        try {
            Terrain.capture(world, region, Material.STONE, SHAPE, BODY, 2);
            throw new AssertionError("Captured an unloaded chunk");
        } catch (IllegalStateException expected) {
            require(!terrain.current(world) && reads[0] == priorReads, "unloaded terrain is refused without block reads");
        }
        System.out.println("PASS capture checks its quota, coverage and freshness");
    }

    private static <T> T stub(Class<T> type, InvocationHandler handler) {
        return type.cast(Proxy.newProxyInstance(type.getClassLoader(), new Class<?>[] {type}, handler));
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

    static Terrain slabWithWall() {
        return slab(Barrier.WALL, SHAPE);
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
