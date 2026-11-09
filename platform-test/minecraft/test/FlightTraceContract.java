// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.probe;

import java.util.List;
import java.util.Optional;
import org.bukkit.Material;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.minecraft.probe.BlockSnapshot.Region;
import rgn.minecraft.probe.NativePlayerFlight.Scenario;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.movement.preparation.PreparationLimits;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.minecraft.probe.Fixture.ZERO;
import static rgn.minecraft.probe.TerrainContract.BODY;
import static rgn.minecraft.probe.TerrainContract.SHAPE;

final class FlightTraceContract {
    private static final Vec3 START = new Vec3(1.5, 82, 1.5);
    private static final int DRIVE_TICKS = 16;
    private static final int TOTAL_TICKS = 72;
    private static final long WORK = 8192;
    private static final long TRACE_BYTES = 16384;
    private static final long INPUT_BYTES = 49152;
    private static final Revision SOURCE = new Revision(1, 1);

    private FlightTraceContract() {}

    static void run(MovementPreparation planner) {
        var model = new PlayerFlightPrediction(.1F, .98F, .91F, .003);
        exerciseProgram(model);
        var trace = model.trace(START, true, 1, DRIVE_TICKS, TOTAL_TICKS);
        var moved = trace.steps().get(DRIVE_TICKS - 1).terminal();
        var stopped = trace.steps().getLast().terminal();
        require(close(moved.position().x() - START.x(), 4.4235214241)
            && close(moved.position().y() - START.y(), 5.4376589035)
            && close(stopped.position().x() - moved.position().x(), 4.255796959)
            && stopped.velocity().equals(ZERO) && stopped.support().isEmpty()
            && trace.steps().get(68).terminal().equals(stopped)
            && !trace.steps().get(67).terminal().velocity().equals(ZERO), "drive and neutral calibration");
        var down = model.trace(START, false, -1, DRIVE_TICKS, TOTAL_TICKS);
        var descended = down.steps().get(DRIVE_TICKS - 1).terminal();
        require(descended.position().x() == START.x()
            && close(START.y() - descended.position().y(), 5.4376589035)
            && down.steps().getLast().terminal().position().y() < descended.position().y(), "signed vertical drift");
        try {
            model.trace(START, true, 1, DRIVE_TICKS, 68);
            throw new AssertionError("Trace ending before rest was accepted");
        } catch (IllegalArgumentException expected) {
            require(expected.getMessage().contains("before rest"), "explicit trace exhaustion");
        }

        var move = new SampledMovement(new Revision(3, 1), trace.initial(), trace.steps(),
            Contact.ENDPOINT_SUPPORT, 0, 0, TRACE_BYTES);
        var free = capture(13, -1);
        var blocked = capture(13, 88);
        var offTrajectory = capture(13, 82);
        var reference = new Bounds(START, stopped.position());
        var phase = new MovementPhase(trace.initial(), stopped, move.model(), TOTAL_TICKS, move.cost(), move.contact());
        require(offTrajectory.validate(BODY, phase, reference, WORK).status() == Status.COLLISION,
            "the control obstruction lies inside the overall enclosure");
        var validator = new SampledVolume(free, move);
        require(validator.validate(BODY, phase, reference, 1).status() == Status.WORK_LIMIT
            && validator.validate(BODY + 1, phase, reference, WORK).status() == Status.REFUSED,
            "validation charges work and checks body ownership");
        prepare(planner, free, move, Status.READY);
        prepare(planner, offTrajectory, move, Status.READY);
        prepare(planner, blocked, move, Status.COLLISION);
        prepare(planner, capture(10, -1), move, Status.MISSING_DATA);
        System.out.println("PASS sampled Creative flight, neutral drift, native admission, collision, coverage and work");
    }

    private static void exerciseProgram(PlayerFlightPrediction model) {
        for (double x : new double[] {-7.5, 1.5, 8.5}) {
            var start = new Vec3(x, 80, 1.5);
            var program = PlayerFlightProgram.build(model, start, Scenario.DETOUR, DRIVE_TICKS, TOTAL_TICKS, TRACE_BYTES);
            var legs = program.legs();
            require(program.nodes().size() == 4 && legs.size() == 4 && legs.get(0).terminal().equals(legs.get(3).terminal())
                && legs.get(1).terminal().position().y() > start.y() && legs.get(3).direction().y() == -1
                && legs.get(3).terminal().position().y() == start.y(), "canonical climb, cross and descent");
        }
    }

    private static VolumeTerrain capture(int maxX, int obstacleY) {
        var region = new Region(0, maxX, 80, 92, 0, 4);
        var cells = new boolean[region.cellCount(1024)];
        if (obstacleY >= 0) {
            cells[(obstacleY - region.floor()) * region.area() + 9 * region.maxZ() + 1] = true;
        }
        return new VolumeTerrain(BlockSnapshot.copy(region, Material.STONE, cells), () -> true,
            ZERO, SHAPE, BODY, Fixture.POSITION_ERROR);
    }

    private static void prepare(MovementPreparation planner, VolumeTerrain terrain, SampledMovement move, Status expected) {
        var terminal = move.steps().getLast().terminal();
        // The input grant includes wire samples, decoded samples and the model grant.
        var request = new MovementSequenceRequest(SOURCE, new Revision(2, 1), BODY, ZERO, move.initial(), terminal,
            List.of(), List.of(move), List.of(new MovementSequenceRequest.Phase(0, terminal, TOTAL_TICKS)),
            new PreparationSettings(0, 0, 0, TOTAL_TICKS),
            new PreparationLimits(WORK, INPUT_BYTES, 1, 1, 4096, 4096, 4096, 4096));
        NavigationPlan plan;
        try {
            plan = planner.prepare(request, new SampledVolume(terrain, move));
        } catch (PlanningException error) {
            require(error.report().status() == expected, "sampled Volume refusal: " + error.report());
            return;
        }
        try (plan) {
            require(expected == Status.READY && plan.phase(0).orElseThrow().terminal().equals(terminal),
                "sampled Volume admission: " + plan.report());
            var observation = new Observation(BODY, SOURCE, 1, 0, move.initial(), Optional.empty());
            var execution = plan.admit(new Revision(4, 1));
            var command = execution.propose(observation, TOTAL_TICKS).command().orElseThrow();
            require(command.kind() == CommandKind.BEGIN, "sampled Volume begin");
            var declined = new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                Issue.DECLINED, Status.READY, Optional.of(observation));
            require(execution.acknowledge(declined).authority() == Authority.FREE, "declined begin has no effects");
        }
    }

    private static boolean close(double actual, double expected) {
        return Math.abs(actual - expected) < 1e-9;
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
