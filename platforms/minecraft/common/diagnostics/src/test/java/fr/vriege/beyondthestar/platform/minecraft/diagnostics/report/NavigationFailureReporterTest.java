package fr.vriege.beyondthestar.platform.minecraft.diagnostics.report;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshQueryState;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationPathExtractionFailure;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationBlockageCause;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationFailureReport;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationBlockedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureReportPublishedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationMeshDebugEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.io.IOException;
import java.time.Clock;
import java.time.Instant;
import java.time.ZoneOffset;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import org.junit.jupiter.api.Test;

final class NavigationFailureReporterTest {
    private static final Instant CAPTURE_TIME = Instant.parse("2026-09-01T08:54:28.123Z");

    @Test
    void capturesCrossLayerEvidenceAndDeduplicatesOneFailedState() {
        List<NavigationFailureReport> reports = new ArrayList<>();
        List<NavigationFailureReportPublishedEvent> published = new ArrayList<>();
        NavigationFailureReporter reporter = new NavigationFailureReporter(
                report -> {
                    reports.add(report);
                    return "/reports/" + report.id() + ".json";
                },
                Map.of("minecraftVersion", "26.1"),
                Clock.fixed(CAPTURE_TIME, ZoneOffset.UTC));
        PlatformRuntime runtime = PlatformRuntime.builder()
                .install(reporter)
                .observe(NavigationFailureReportPublishedEvent.class, 0, (event, publisher) -> published.add(event))
                .build();

        WorldVector start = new WorldVector(1.0, 64.0, 2.0);
        WorldVector goal = new WorldVector(3.0, 65.0, 4.0);
        MovementGuidance guidance =
                new MovementGuidance(goal, goal, start, 0.25, 4L, 0, MovementMode.JUMP, true, false);
        runtime.publish(new NavigationTargetEvent(7L, goal, 0.35));
        runtime.publish(new PlayerFrameEvent(
                10L, new PlayerFrame(20L, 0.05F, start, WorldVector.ZERO, 0.0F, 0.0F, true, false, false)));
        runtime.publish(new NavigationGeometryEvent(
                10L,
                7L,
                new WorldGeometry(
                        new WorldVector(0.0, 63.0, 0.0), new WorldVector(5.0, 67.0, 5.0), goal, true, new float[] {
                            0.0F, 64.0F, 0.0F, 1.0F, 64.0F, 0.0F, 0.0F, 64.0F, 1.0F
                        })));
        runtime.publish(new NavigationRouteEvent(11L, 7L, List.of(start, goal), true));
        runtime.publish(new NavigationMeshDebugEvent(
                11L,
                7L,
                new NavigationMeshDebugSnapshot(
                        NavigationMeshQueryState.CORRIDOR_FAILED,
                        NavigationPathExtractionFailure.NONE,
                        start,
                        goal,
                        Optional.of(start),
                        Optional.of(goal),
                        0L,
                        8_192L,
                        8_192L,
                        Optional.empty(),
                        List.of(),
                        List.of(),
                        List.of(new NavigationMeshLink(start, goal, 0.5, 73L, false, false, true, true, false)))));
        runtime.publish(new NavigationExecutionPlanEvent(
                12L, 7L, List.of(new MovementPlanSegment(0, start, goal, MovementMode.JUMP)), true));
        runtime.publish(new MovementGuidanceEvent(13L, guidance));
        runtime.publish(new MovementActuationEvent(13L, new MovementActuation(1.0F, 0.0F, true, false, false, true)));
        runtime.publish(new MovementKeyChordEvent(13L, new MovementKeyChord(1, 0)));
        runtime.publish(new NavigationBlockedEvent(14L, 7L, start, 2.5F, 4L, NavigationBlockageCause.NO_PROGRESS));
        IllegalStateException cause = new IllegalStateException("jump input made no progress");
        runtime.publish(NavigationFailureEvent.fromThrowable(15L, "movement-update", cause));
        NavigationStatus failed = new NavigationStatus(7L, NavigationPhase.FAILED, goal, "movement-update failed");
        runtime.publish(new NavigationStatusEvent(15L, failed));
        runtime.publish(new NavigationStatusEvent(15L, failed));

        assertEquals(1, reports.size());
        NavigationFailureReport report = reports.getFirst();
        assertEquals("BTS-20260901-085428.123-7-1", report.id());
        assertEquals("movement-update", report.operation());
        assertEquals(IllegalStateException.class.getName(), report.failure().type());
        assertTrue(report.failure().stackTrace().stream()
                .anyMatch(frame -> frame.contains("NavigationFailureReporterTest")));
        assertEquals(start, report.playerFrame().position());
        assertEquals(List.of(start, goal), report.route());
        assertTrue(report.executionPlanTruncated());
        assertEquals(List.of(start, goal), report.executionPlan().getFirst().points());
        assertEquals(guidance, report.guidance());
        assertNotNull(report.navigationMesh());
        assertEquals(1L, report.navigationMesh().detachedLinkCount());
        assertTrue(report.navigationMesh().generatedLinkLimitReached());
        assertTrue(report.actuation().jump());
        assertEquals(new MovementKeyChord(1, 0), report.keyChord());
        assertNotNull(report.blockage());
        assertNotNull(report.replayCase());
        assertEquals(1, report.replayCase().geometry().triangleCount());
        assertEquals("26.1", report.environment().get("minecraftVersion"));
        assertEquals(1, published.size());
        assertTrue(published.getFirst().persisted());
        assertTrue(published.getFirst().destination().endsWith(report.id() + ".json"));
    }

    @Test
    void containsPersistenceFailuresWithoutBreakingTheEventLoop() {
        List<NavigationFailureReportPublishedEvent> published = new ArrayList<>();
        NavigationFailureReporter reporter = new NavigationFailureReporter(
                report -> {
                    throw new IOException("disk unavailable");
                },
                Map.of(),
                Clock.fixed(CAPTURE_TIME, ZoneOffset.UTC));
        PlatformRuntime runtime = PlatformRuntime.builder()
                .install(reporter)
                .observe(NavigationFailureReportPublishedEvent.class, 0, (event, publisher) -> published.add(event))
                .build();

        runtime.publish(
                new NavigationStatusEvent(3L, new NavigationStatus(2L, NavigationPhase.FAILED, null, "query failed")));

        assertEquals(1, published.size());
        assertFalse(published.getFirst().persisted());
        assertEquals("disk unavailable", published.getFirst().detail());
    }

    @Test
    void persistsReplayWhenStatusFailureHasNoTypedCause() {
        List<NavigationFailureReport> reports = new ArrayList<>();
        NavigationFailureReporter reporter = new NavigationFailureReporter(
                report -> {
                    reports.add(report);
                    return "/reports/" + report.id() + ".json";
                },
                Map.of(),
                Clock.fixed(CAPTURE_TIME, ZoneOffset.UTC));
        PlatformRuntime runtime = PlatformRuntime.builder().install(reporter).build();
        WorldVector start = new WorldVector(1.0, 64.0, 2.0);
        WorldVector goal = new WorldVector(3.0, 64.0, 4.0);

        runtime.publish(new NavigationTargetEvent(7L, goal, 0.35));
        runtime.publish(new PlayerFrameEvent(
                8L, new PlayerFrame(8L, 0.05F, start, WorldVector.ZERO, 0.0F, 0.0F, true, false, false)));
        runtime.publish(new NavigationGeometryEvent(
                9L,
                7L,
                new WorldGeometry(
                        new WorldVector(0.0, 63.0, 0.0), new WorldVector(5.0, 67.0, 5.0), goal, true, new float[] {
                            0.0F, 64.0F, 0.0F, 1.0F, 64.0F, 0.0F, 0.0F, 64.0F, 1.0F
                        })));
        runtime.publish(
                new NavigationStatusEvent(10L, new NavigationStatus(7L, NavigationPhase.FAILED, goal, "query failed")));

        assertEquals(1, reports.size());
        assertNotNull(reports.getFirst().replayCase());
        assertEquals(
                "navigation-status-failure", reports.getFirst().replayCase().observedFailureType());
    }
}
