package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementRoutePoint;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementContext;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementExecutionPlan;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPrimitiveRegistry;
import java.util.List;
import org.junit.jupiter.api.Test;

final class MovementExecutionPlanTest {
    private static final MovementContext CONTEXT = new MovementContext(MovementPhysics.vanillaPlayer());
    private static final MovementPrimitiveRegistry REGISTRY = MovementPrimitiveRegistry.vanillaGround();

    @Test
    void classifiesEveryDirectedPhysicalTransition() {
        MovementExecutionPlan plan = compile(List.of(
                point(0.0, 0.0), point(1.0, 0.0), point(2.0, 0.5), point(3.0, 1.5), point(4.0, 1.0), point(5.0, -1.0)));

        assertEquals(
                List.of(
                        MovementMode.WALK,
                        MovementMode.STEP_UP,
                        MovementMode.JUMP,
                        MovementMode.STEP_DOWN,
                        MovementMode.FALL),
                plan.segments().stream().map(segment -> segment.mode()).toList());
    }

    @Test
    void rejectsAHostInexecutableSegment() {
        IllegalArgumentException failure =
                assertThrows(IllegalArgumentException.class, () -> compile(List.of(point(0.0, 0.0), point(1.0, 4.0))));

        assertTrue(failure.getMessage().contains("segment 0"));
        assertTrue(failure.getMessage().contains("height=+4.000"));
        assertTrue(failure.getMessage().contains("horizontal=1.000"));
    }

    @Test
    void acceptsNativeHeightQuantizationAtPhysicalBoundaries() {
        MovementPhysics physics = MovementPhysics.vanillaPlayer();
        double quantizedStep = physics.maximumStepHeight() + physics.verticalTolerance() * 0.5;
        double quantizedJump = physics.maximumJumpRise() + physics.verticalTolerance() * 0.5;
        MovementExecutionPlan plan = compile(
                List.of(point(0.0, 0.0), point(0.25, quantizedStep), point(0.5, quantizedStep + quantizedJump)));

        assertEquals(
                List.of(MovementMode.STEP_UP, MovementMode.JUMP),
                plan.segments().stream().map(segment -> segment.mode()).toList());
    }

    @Test
    void projectsBackToTheRouteBeforeSelectingTheNextSegment() {
        MovementExecutionPlan plan = compile(List.of(point(0.0, 0.0), point(1.0, 0.0), point(2.0, 0.0)));

        MovementExecutionPlan.Guidance first = plan.guide(new WorldVector(0.2, 0.0, 0.4));
        assertEquals(0, first.segmentIndex());
        assertEquals(new WorldVector(1.0, 0.0, 0.0), first.target());
        assertEquals(new WorldVector(0.2, 0.0, 0.0), first.projection());
        assertEquals(0.4, first.crossTrackError(), 1.0E-9);

        MovementExecutionPlan.Guidance second = plan.guide(new WorldVector(0.9, 0.0, 0.1));
        assertEquals(1, second.segmentIndex());
        assertEquals(new WorldVector(2.0, 0.0, 0.0), second.target());
    }

    @Test
    void selectsAContinuousLookaheadOnlyInsideTheNativeClearanceEnvelope() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(richPoint(0.0, 0.0, 2.0), richPoint(1.0, 0.0, 2.0), richPoint(2.0, 0.0, 2.0)),
                REGISTRY,
                CONTEXT);

        MovementExecutionPlan.Guidance guidance = plan.guide(new WorldVector(0.2, 0.0, 0.0));

        assertEquals(new WorldVector(1.45, 0.0, 0.0), guidance.target());
    }

    @Test
    void preservesAnExecutableTransitionInsteadOfSmoothingAcrossIt() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(richPoint(0.0, 0.0, 2.0), richPoint(1.0, 0.0, 2.0), richPoint(2.0, 1.0, 2.0)),
                REGISTRY,
                CONTEXT);

        MovementExecutionPlan.Guidance guidance = plan.guide(new WorldVector(0.2, 0.0, 0.0));

        assertEquals(new WorldVector(1.0, 0.0, 0.0), guidance.target());
    }

    @Test
    void refusesToCutAcrossANarrowRightAngleCorridor() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(
                        corridorPoint(0.0, 0.0, 0.2),
                        corridorPoint(0.5, 0.0, 0.2),
                        corridorPoint(1.0, 0.0, 0.2),
                        corridorPoint(1.0, 0.5, 0.2)),
                REGISTRY,
                CONTEXT);

        MovementExecutionPlan.Guidance guidance = plan.guide(new WorldVector(0.2, 0.0, 0.0));

        assertEquals(new WorldVector(1.0, 0.0, 0.0), guidance.target());
    }

    @Test
    void removesAWalkOnlyTriangularHookInsideAWideNativeCorridor() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(corridorPoint(0.0, 0.0, 2.0), corridorPoint(1.0, 1.0, 2.0), corridorPoint(2.0, 0.0, 2.0)),
                REGISTRY,
                CONTEXT);

        assertEquals(1, plan.segments().size());
        assertEquals(new WorldVector(2.0, 0.0, 0.0), plan.segments().getFirst().to());
    }

    @Test
    void neverSimplifiesAcrossAJumpTransition() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(
                        richPoint(0.0, 0.0, 2.0),
                        richPoint(1.0, 0.0, 2.0),
                        richPoint(2.0, 1.0, 2.0),
                        richPoint(3.0, 1.0, 2.0)),
                REGISTRY,
                CONTEXT);

        assertEquals(
                List.of(MovementMode.WALK, MovementMode.JUMP, MovementMode.WALK),
                plan.segments().stream().map(segment -> segment.mode()).toList());
    }

    @Test
    void aimsAtTheLandingOfAHorizontalJumpInsteadOfCuttingTheFollowingCorner() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(
                        richPoint(0.0, 0.0, 2.0),
                        richPoint(1.0, 1.0, 2.0),
                        new MovementRoutePoint(new WorldVector(1.0, 1.0, 1.0), 2.0, 1.0)),
                REGISTRY,
                CONTEXT);

        MovementExecutionPlan.Guidance guidance = plan.guide(new WorldVector(0.1, 0.0, 0.0));

        assertEquals(MovementMode.JUMP, guidance.evaluation().mode());
        assertEquals(new WorldVector(1.0, 1.0, 0.0), guidance.target());
    }

    @Test
    void aimsPastAPurelyVerticalJumpToCreateTakeoffMomentum() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(
                        richPoint(0.0, 0.0, 2.0),
                        richPoint(1.0, 0.0, 2.0),
                        richPoint(1.0, 1.0, 2.0),
                        richPoint(2.0, 1.0, 2.0)),
                REGISTRY,
                CONTEXT);

        MovementExecutionPlan.Guidance guidance = plan.guide(new WorldVector(0.9, 0.0, 0.0));

        assertEquals(MovementMode.JUMP, guidance.evaluation().mode());
        assertEquals(new WorldVector(2.0, 1.0, 0.0), guidance.target());
    }

    @Test
    void removesAClosedWalkLoopBeforeCompilingSegments() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(
                        corridorPoint(0.0, 0.0, 2.0),
                        corridorPoint(1.0, 0.0, 2.0),
                        corridorPoint(2.0, 0.0, 2.0),
                        corridorPoint(3.0, 0.0, 2.0),
                        corridorPoint(2.0, 0.0, 2.0),
                        corridorPoint(1.0, 0.0, 2.0),
                        corridorPoint(0.0, 0.0, 2.0),
                        corridorPoint(4.0, 0.0, 2.0)),
                REGISTRY,
                CONTEXT);

        assertEquals(1, plan.segments().size());
        assertEquals(new WorldVector(4.0, 0.0, 0.0), plan.segments().getFirst().to());
    }

    @Test
    void localProjectionCannotSkipAnUnreachedJump() {
        MovementExecutionPlan plan = MovementExecutionPlan.compileRoute(
                List.of(
                        richPoint(0.0, 0.0, 2.0),
                        richPoint(1.0, 0.0, 2.0),
                        richPoint(2.0, 1.0, 2.0),
                        richPoint(3.0, 1.0, 2.0),
                        richPoint(4.0, 2.0, 2.0)),
                REGISTRY,
                CONTEXT);

        MovementExecutionPlan.Guidance guidance = plan.guide(new WorldVector(0.5, 0.0, 0.0));

        assertEquals(MovementMode.WALK, guidance.evaluation().mode());
        assertEquals(0, guidance.segmentIndex());
    }

    private static MovementExecutionPlan compile(List<WorldVector> route) {
        return MovementExecutionPlan.compile(route, REGISTRY, CONTEXT);
    }

    private static WorldVector point(double x, double y) {
        return new WorldVector(x, y, 0.0);
    }

    private static MovementRoutePoint richPoint(double x, double y, double radius) {
        return new MovementRoutePoint(point(x, y), radius, 1.0);
    }

    private static MovementRoutePoint corridorPoint(double x, double z, double radius) {
        return new MovementRoutePoint(new WorldVector(x, 0.0, z), radius, 1.0);
    }
}
