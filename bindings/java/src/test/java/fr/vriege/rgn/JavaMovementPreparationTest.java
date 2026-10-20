package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.movement.MovementController;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementPredictionMode;
import fr.vriege.rgn.navigation.movement.MovementPreparationStatus;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.trajectory.MotionPlanConfig;
import fr.vriege.rgn.navigation.trajectory.SmoothingConfig;
import fr.vriege.rgn.navigation.trajectory.SmoothingCurve;
import fr.vriege.rgn.navigation.trajectory.SmoothingOptimizer;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.util.List;

final class JavaMovementPreparationTest {
    private JavaMovementPreparationTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static final Vec3 START = new Vec3(.5F, 1.5F, 1.5F), GOAL = new Vec3(3.5F, 1.5F, 1.5F);
    private static final List<MovementPredictionMode> MODES =
            List.of(MovementPredictionMode.TRACKING, MovementPredictionMode.BRAKING_PREFIX);
    private static final MotionScheduleConfig SCHEDULE = new MotionScheduleConfig(0, .05F, 2000, 0, Vec3.ZERO);

    private static MovementController source(RGN sdk) {
        var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        var config = MovementControllerConfig.defaults()
                .withMotionPlan(MotionPlanConfig.defaults()
                        .withSmoothing(SmoothingConfig.defaults()
                                .withCurve(SmoothingCurve.POLYLINE)
                                .withOptimizer(SmoothingOptimizer.NONE)));
        var controller = sdk.createMovementController(profile, config);
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)), 1));
                var engine = sdk.createNavigationEngine();
                var agent = engine.createAgent(profile, config)) {
            engine.addVolume(volume);
            agent.navigate(START, GOAL);
            try (var plan = agent.motionPlan()) {
                controller.setMotionPlan(plan);
            }
            return controller;
        } catch (RuntimeException | Error failure) {
            controller.close();
            throw failure;
        }
    }

    private static void retainedResult(RGN sdk) {
        var initial = MovementState.stationaryAt(START);
        try (var budget = sdk.retainedMemoryBudget(1048576)) {
            var source = source(sdk);
            try {
                var control = ExecutionControl.defaults().memory(budget);
                try (var reversed = source.prepare(
                        initial,
                        List.of(MovementPredictionMode.BRAKING_PREFIX, MovementPredictionMode.TRACKING),
                        SCHEDULE,
                        control)) {
                    check(
                            reversed.info().status() == MovementPreparationStatus.SUCCESS
                                    && reversed.info().selectedMode().orElseThrow()
                                            == MovementPredictionMode.BRAKING_PREFIX
                                    && reversed.info().attempts() == 1,
                            "caller order and the nondefault native identity survive Java transport");
                }
                var prepared = source.prepare(initial, MODES, SCHEDULE, control);
                try {
                    var info = prepared.info();
                    check(
                            info.status() == MovementPreparationStatus.SUCCESS
                                    && info.attempts() == 1
                                    && info.selectedMode().orElseThrow() == MovementPredictionMode.TRACKING
                                    && info.refusal().isEmpty(),
                            "first authorized success has an exact native diagnostic");
                    var forecast = prepared.forecast();
                    check(
                            info.pointCount() == forecast.points().size()
                                    && forecast.points().getFirst().position().equals(START)
                                    && info.forecastSteps() == forecast.steps(),
                            "owned packed forecast is copied exactly");
                    try (var copy = prepared.controller()) {
                        source.close();
                        try (var replay = copy.prepare(
                                initial, List.of(info.selectedMode().orElseThrow()), SCHEDULE, control)) {
                            check(
                                    replay.info().status() == MovementPreparationStatus.SUCCESS
                                            && replay.forecast().equals(forecast),
                                    "exported controller is initial and reproduces the forecast after source owners close");
                        }
                        prepared.close();
                        check(
                                budget.info().usedBytes() > 0,
                                "independent controller keeps its own identifier/owner charge");
                        check(
                                copy.update(initial, SCHEDULE.timeStep()).valid(),
                                "controller does not retain a dead preparation guard");
                    }
                } finally {
                    prepared.close();
                }
                check(budget.info().usedBytes() == 0, "all admitted result and controller storage retires");
            } finally {
                source.close();
            }
        }
    }

    private static void refusals(RGN sdk) {
        var initial = MovementState.stationaryAt(START);
        try (var source = source(sdk);
                var zero = sdk.retainedMemoryBudget(0);
                var token = sdk.cancellationToken()) {
            try (var result = source.prepare(
                    initial, MODES, SCHEDULE, ExecutionControl.defaults().memory(zero))) {
                var info = result.info();
                check(
                        info.status() == MovementPreparationStatus.BUDGET_EXCEEDED
                                && info.attempts() == 0
                                && info.segmentQueries() == 0
                                && info.pointCount() == 0,
                        "zero admission publishes only a refusal");
            }
            token.cancel();
            try (var result = source.prepare(
                    initial, MODES, SCHEDULE, ExecutionControl.defaults().cancellation(token))) {
                check(
                        result.info().status() == MovementPreparationStatus.CANCELLED
                                && result.info().attempts() == 0,
                        "whole-call cancellation precedes every mode trial");
            }
            var one = new MotionScheduleConfig(0, SCHEDULE.timeStep(), 1, 0, Vec3.ZERO);
            try (var result = source.prepare(initial, MODES, one)) {
                var info = result.info();
                check(
                        info.status() == MovementPreparationStatus.BUDGET_EXCEEDED
                                && info.attempts() == 1
                                && info.physicalSteps() == 1
                                && info.pointCount() == 0,
                        "next mode receives no fresh step allowance and no partial prefix escapes");
                try {
                    result.forecast();
                    throw new AssertionError("refused forecast published");
                } catch (IllegalStateException expected) {
                    check(expected.getMessage().contains("BUDGET_EXCEEDED"), "exact refusal retained");
                }
            }
            try {
                source.prepare(initial, List.of(), SCHEDULE).close();
                throw new AssertionError("implicit alternatives admitted");
            } catch (IllegalArgumentException expected) {
                /* Explicit nonempty permission is required. */
            }
        }
        try (var empty = sdk.createMovementController(AgentProfile.defaults(), MovementControllerConfig.defaults());
                var result = empty.prepare(initial, MODES, SCHEDULE)) {
            check(
                    result.info().status() == MovementPreparationStatus.UNSUPPORTED_PLAN
                            && result.info().pointCount() == 0,
                    "a controller without a retained plan remains explicitly unsupported");
        }
    }

    static void run() {
        var sdk = RGN.loadDefault();
        retainedResult(sdk);
        refusals(sdk);
    }
}
