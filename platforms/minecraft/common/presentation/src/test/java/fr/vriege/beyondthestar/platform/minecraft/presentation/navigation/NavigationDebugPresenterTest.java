package fr.vriege.beyondthestar.platform.minecraft.presentation.navigation;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.CaptureChunkState;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldCaptureChunk;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshDebugSnapshot;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshPolygon;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshQueryState;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationMeshTile;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationPathExtractionFailure;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementGuidance;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationPhase;
import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationStatus;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCaptureChunksEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationExecutionPlanEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationGeometryEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationMeshDebugEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationQueryDiagnosticsEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRouteEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationStatusEvent;
import fr.vriege.beyondthestar.platform.minecraft.presentation.hud.HudText;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldArrow;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldBox;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldLine;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldMovingMarker;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldPolyline;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldRenderDepth;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldScene;
import fr.vriege.beyondthestar.platform.minecraft.presentation.world.WorldTriangle;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.util.List;
import java.util.Optional;
import org.junit.jupiter.api.Test;

final class NavigationDebugPresenterTest {
    @Test
    void lowAndMediumUseNativeSamplesAndNeverBridgeATruncatedPreview() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector start = new WorldVector(0, 64, 0);
        WorldVector bend = new WorldVector(1, 64, 2);
        WorldVector end = new WorldVector(3, 64, 3);
        WorldVector goal = new WorldVector(10, 64, 0);
        runtime.publish(new NavigationStatusEvent(
                1, new NavigationStatus(5, NavigationPhase.FOLLOWING_PATH, goal, "tracking")));
        runtime.publish(new NavigationRouteEvent(2, 5, List.of(start, goal), true));
        runtime.publish(new NavigationExecutionPlanEvent(
                3, 5, List.of(new MovementPlanSegment(0, List.of(start, bend, end), MovementMode.WALK)), true));
        for (var level : List.of(NavigationDebugLevel.LOW, NavigationDebugLevel.MEDIUM)) {
            presenter.setLevel(level);
            var paths = presenter.scene().primitives().stream()
                    .filter(WorldPolyline.class::isInstance)
                    .map(WorldPolyline.class::cast)
                    .toList();
            assertEquals(1, paths.size());
            assertEquals(List.of(start, bend, end), paths.getFirst().points());
        }
        assertTrue(presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .anyMatch(text -> text.value().contains("Preview truncated")));
    }

    @Test
    void keepsTheActiveMinecraftKeysVisibleWithoutTechnicalStatusDetails() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector goal = new WorldVector(8.0, 64.0, 2.0);

        runtime.publish(new NavigationStatusEvent(
                1L,
                new NavigationStatus(
                        9L, NavigationPhase.FOLLOWING_PATH, goal, "12 path points · build 4 ms (cache miss)")));
        runtime.publish(new MovementActuationEvent(2L, new MovementActuation(1.0F, -1.0F, true, true, false, true)));
        runtime.publish(new MovementKeyChordEvent(3L, new MovementKeyChord(1, -1)));

        List<String> lines = presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .map(HudText::value)
                .toList();
        assertTrue(lines.contains("Keys Z + Q + JUMP + SPRINT"));
        assertFalse(lines.stream().anyMatch(line -> line.contains("cache miss")));
        assertFalse(lines.stream().anyMatch(line -> line.contains("heap")));
    }

    @Test
    void startsWithMediumVisualDetail() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();

        assertEquals(NavigationDebugLevel.MEDIUM, presenter.level());
        assertTrue(presenter.enabled());
        assertFalse(presenter.toggle());
        assertTrue(presenter.toggle());
        assertEquals(NavigationDebugLevel.MEDIUM, presenter.level());
    }

    @Test
    void projectsNavigationEventsIntoHostIndependentModels() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        presenter.setLevel(NavigationDebugLevel.MEDIUM);
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector goal = new WorldVector(12.0, 64.0, -8.0);

        runtime.publish(new NavigationStatusEvent(
                1L, new NavigationStatus(7L, NavigationPhase.FOLLOWING_PATH, goal, "tracking")));
        runtime.publish(new NavigationRouteEvent(2L, 7L, List.of(WorldVector.ZERO, goal), true));
        runtime.tick(frame(0L, WorldVector.ZERO));
        runtime.publish(new NavigationExecutionPlanEvent(
                3L, 7L, List.of(new MovementPlanSegment(0, WorldVector.ZERO, goal, MovementMode.JUMP))));
        runtime.publish(new MovementGuidanceEvent(
                4L,
                new MovementGuidance(
                        goal, goal, new WorldVector(0.0, 0.0, -0.25), 0.25, 1L, 0, MovementMode.JUMP, true, false)));

        HudText phase = (HudText) presenter.panel().elements().getFirst();
        assertEquals("FOLLOWING PATH  #7", phase.value());
        WorldPolyline route = presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .findFirst()
                .orElseThrow();
        assertEquals(WorldRenderDepth.DEPTH_TESTED, route.depth());
        WorldPolyline executionSegment = presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .filter(polyline -> polyline.color() == 0xFFFFC857)
                .findFirst()
                .orElseThrow();
        assertEquals(WorldRenderDepth.DEPTH_TESTED, executionSegment.depth());
        assertEquals(
                List.of(WorldVector.ZERO, goal),
                executionSegment.points(),
                "a Ground jump has endpoints, not a certified parabola invented by the renderer");
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldArrow.class::isInstance));
        assertFalse(presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .anyMatch(text -> text.value().contains("cross-track 0.25")));
        WorldScene cachedScene = presenter.scene();
        assertSame(cachedScene, presenter.scene());

        runtime.publish(new NavigationQueryDiagnosticsEvent(
                3L,
                new NavigationQueryDiagnostics(
                        7L,
                        WorldVector.ZERO,
                        goal,
                        2.5,
                        3.6,
                        42L,
                        12L,
                        2,
                        1,
                        new float[] {0.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F, 0.0F, 1.0F},
                        NavigationProjectionOutcome.START_REJECTED)));

        presenter.setLevel(NavigationDebugLevel.HIGH);
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldTriangle.class::isInstance));
        assertTrue(presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .anyMatch(text -> text.value().contains("START REJECTED")));

        assertFalse(presenter.toggle());
        assertTrue(presenter.scene().primitives().isEmpty());
    }

    @Test
    void exposesStableLowMediumHighAndNoneWorldDetailLevels() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector goal = new WorldVector(8.0, 64.0, 2.0);
        runtime.publish(new NavigationStatusEvent(
                1L, new NavigationStatus(9L, NavigationPhase.FOLLOWING_PATH, goal, "tracking")));
        runtime.publish(new NavigationRouteEvent(2L, 9L, List.of(WorldVector.ZERO, goal), true));
        runtime.tick(frame(0L, WorldVector.ZERO));
        runtime.publish(new NavigationExecutionPlanEvent(
                3L, 9L, List.of(new MovementPlanSegment(0, WorldVector.ZERO, goal, MovementMode.WALK))));
        runtime.publish(new MovementGuidanceEvent(
                4L, new MovementGuidance(goal, goal, WorldVector.ZERO, 0.0, 1L, 0, MovementMode.WALK, false, false)));
        runtime.publish(new NavigationQueryDiagnosticsEvent(
                5L,
                new NavigationQueryDiagnostics(
                        9L,
                        WorldVector.ZERO,
                        goal,
                        2.0,
                        3.6,
                        12L,
                        24L,
                        4,
                        3,
                        new float[] {0.0F, 64.0F, 0.0F, 0.0F, 64.0F, 1.0F, 1.0F, 64.0F, 1.0F},
                        NavigationProjectionOutcome.SUCCESS)));

        presenter.setLevel(NavigationDebugLevel.LOW);
        assertFalse(presenter.scene().primitives().stream().anyMatch(WorldArrow.class::isInstance));
        assertFalse(presenter.scene().primitives().stream().anyMatch(WorldLine.class::isInstance));
        assertFalse(presenter.scene().primitives().stream().anyMatch(WorldTriangle.class::isInstance));

        presenter.setLevel(NavigationDebugLevel.MEDIUM);
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldArrow.class::isInstance));
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldLine.class::isInstance));
        assertFalse(presenter.scene().primitives().stream().anyMatch(WorldTriangle.class::isInstance));

        presenter.setLevel(NavigationDebugLevel.HIGH);
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldTriangle.class::isInstance));
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldBox.class::isInstance));

        presenter.setLevel(NavigationDebugLevel.NONE);
        assertTrue(presenter.scene().primitives().isEmpty());
    }

    @Test
    void retainsTickEndpointsForRenderInterpolation() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector first = new WorldVector(1.0, 64.0, 2.0);
        WorldVector second = new WorldVector(2.0, 64.5, 4.0);

        runtime.tick(frame(0L, first));
        runtime.tick(frame(1L, second));

        WorldMovingMarker marker = presenter.scene().primitives().stream()
                .filter(WorldMovingMarker.class::isInstance)
                .map(WorldMovingMarker.class::cast)
                .findFirst()
                .orElseThrow();
        assertEquals(first, marker.previousPosition());
        assertEquals(second, marker.position());
    }

    @Test
    void rendersCapturedGeometryWithoutAWorldHeightCaptureBox() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector goal = new WorldVector(24.0, 64.0, 8.0);
        runtime.publish(new NavigationStatusEvent(
                1L, new NavigationStatus(15L, NavigationPhase.CAPTURING_WORLD, goal, "capturing")));
        runtime.publish(new NavigationCaptureChunksEvent(
                2L,
                15L,
                List.of(
                        new WorldCaptureChunk(
                                new WorldVector(0.0, 32.0, 0.0),
                                new WorldVector(16.0, 96.0, 16.0),
                                true,
                                CaptureChunkState.CAPTURING),
                        new WorldCaptureChunk(
                                new WorldVector(16.0, 32.0, 0.0),
                                new WorldVector(32.0, 96.0, 16.0),
                                false,
                                CaptureChunkState.PENDING))));
        runtime.publish(new NavigationGeometryEvent(
                3L,
                15L,
                new WorldGeometry(
                        new WorldVector(0.0, 32.0, 0.0), new WorldVector(32.0, 96.0, 16.0), goal, true, new float[] {
                            0.0F, 64.0F, 0.0F, 0.0F, 64.0F, 1.0F, 1.0F, 64.0F, 1.0F,
                            0.0F, 64.0F, 0.0F, 1.0F, 64.0F, 1.0F, 1.0F, 64.0F, 0.0F
                        })));

        presenter.setLevel(NavigationDebugLevel.LOW);
        assertFalse(presenter.scene().primitives().stream().anyMatch(WorldTriangle.class::isInstance));
        assertFalse(presenter.scene().primitives().stream().anyMatch(WorldBox.class::isInstance));

        presenter.setLevel(NavigationDebugLevel.MEDIUM);
        assertEquals(
                0,
                presenter.scene().primitives().stream()
                        .filter(WorldTriangle.class::isInstance)
                        .count());
        assertEquals(
                0,
                presenter.scene().primitives().stream()
                        .filter(WorldBox.class::isInstance)
                        .count());

        presenter.setLevel(NavigationDebugLevel.HIGH);
        assertEquals(
                2,
                presenter.scene().primitives().stream()
                        .filter(WorldTriangle.class::isInstance)
                        .count());
        assertEquals(
                0,
                presenter.scene().primitives().stream()
                        .filter(WorldBox.class::isInstance)
                        .count());
        assertFalse(presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .anyMatch(text -> text.value().contains("Input 2/2 surface tris · 2 source regions (1 route)")));
    }

    @Test
    void samplesCapturedGeometryAsCompleteFaces() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector goal = new WorldVector(60_000.0, 64.0, 0.0);
        runtime.publish(new NavigationStatusEvent(
                1L, new NavigationStatus(16L, NavigationPhase.CAPTURING_WORLD, goal, "capturing")));

        int faceCount = 30_000;
        float[] geometry = new float[faceCount * 18];
        for (int face = 0; face < faceCount; ++face) {
            int offset = face * 18;
            float x = face * 2.0F;
            float[] quad = {
                x, 64.0F, 0.0F, x, 64.0F, 1.0F, x + 1.0F, 64.0F, 1.0F, x, 64.0F, 0.0F, x + 1.0F, 64.0F, 1.0F, x + 1.0F,
                64.0F, 0.0F
            };
            System.arraycopy(quad, 0, geometry, offset, quad.length);
        }
        runtime.publish(new NavigationGeometryEvent(
                2L,
                16L,
                new WorldGeometry(
                        new WorldVector(0.0, 63.0, -1.0), new WorldVector(60_000.0, 66.0, 2.0), goal, true, geometry)));

        presenter.setLevel(NavigationDebugLevel.HIGH);
        List<WorldTriangle> displayed = presenter.scene().primitives().stream()
                .filter(WorldTriangle.class::isInstance)
                .map(WorldTriangle.class::cast)
                .toList();
        assertEquals(12_000, displayed.size());
        for (int index = 0; index < displayed.size(); index += 2) {
            WorldTriangle first = displayed.get(index);
            WorldTriangle second = displayed.get(index + 1);
            assertEquals(first.a(), second.a());
            assertEquals(first.c(), second.b());
        }
    }

    @Test
    void rendersNativeMeshAsCellsCorridorFrontierBeaconsAndTraversalArcs() {
        NavigationDebugPresenter presenter = new NavigationDebugPresenter();
        PlatformRuntime runtime = PlatformRuntime.builder().install(presenter).build();
        WorldVector start = new WorldVector(1.0, 64.0, 1.0);
        WorldVector goal = new WorldVector(5.0, 65.0, 1.0);
        List<WorldVector> polygon = List.of(
                new WorldVector(0.0, 64.0, 0.0),
                new WorldVector(2.0, 64.0, 0.0),
                new WorldVector(2.0, 64.0, 2.0),
                new WorldVector(0.0, 64.0, 2.0));
        runtime.publish(new NavigationStatusEvent(
                1L, new NavigationStatus(17L, NavigationPhase.FINDING_PATH, goal, "querying")));
        runtime.publish(new NavigationMeshDebugEvent(
                2L,
                17L,
                new NavigationMeshDebugSnapshot(
                        NavigationMeshQueryState.CORRIDOR_PARTIAL,
                        NavigationPathExtractionFailure.NONE,
                        start,
                        goal,
                        Optional.of(start),
                        Optional.of(new WorldVector(4.8, 65.0, 1.0)),
                        1L,
                        3L,
                        8_192L,
                        Optional.empty(),
                        List.of(new NavigationMeshTile(
                                new WorldVector(0.0, 63.0, 0.0), new WorldVector(8.0, 68.0, 8.0), 0, 0, 0, 0L, 2L)),
                        List.of(
                                new NavigationMeshPolygon(polygon, 41L, 0, true, true, false, false, false),
                                new NavigationMeshPolygon(
                                        polygon.stream()
                                                .map(point -> point.add(new WorldVector(2.0, 0.0, 0.0)))
                                                .toList(),
                                        42L,
                                        0,
                                        true,
                                        false,
                                        false,
                                        false,
                                        true)),
                        List.of(
                                new NavigationMeshLink(start, goal, 0.5, 73L, true, true, true, true, true),
                                new NavigationMeshLink(start, goal, 0.5, 74L, false, false, true, true, false),
                                new NavigationMeshLink(start, goal, 0.5, 75L, false, false, false, false, false),
                                new NavigationMeshLink(
                                        new WorldVector(100.0, 64.0, 100.0),
                                        new WorldVector(101.0, 65.0, 100.0),
                                        0.5,
                                        76L,
                                        false,
                                        false,
                                        true,
                                        false,
                                        false)))));

        presenter.setLevel(NavigationDebugLevel.MEDIUM);
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldBox.class::isInstance));
        assertTrue(presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .anyMatch(line -> line.color() == 0xFFE8FFFF));
        assertTrue(presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .anyMatch(line -> line.color() == 0xFFFF9F43 && line.points().size() == 19));
        assertFalse(presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .anyMatch(line -> line.color() == 0xFFFF3D71));
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldArrow.class::isInstance));
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldLine.class::isInstance));

        presenter.setLevel(NavigationDebugLevel.HIGH);
        assertTrue(presenter.scene().primitives().stream().anyMatch(WorldBox.class::isInstance));
        assertTrue(presenter.scene().primitives().stream()
                .filter(WorldPolyline.class::isInstance)
                .map(WorldPolyline.class::cast)
                .anyMatch(line -> line.color() == 0x909C7BFF));
        assertEquals(
                1L,
                presenter.scene().primitives().stream()
                        .filter(WorldPolyline.class::isInstance)
                        .map(WorldPolyline.class::cast)
                        .filter(line -> line.color() == 0xFFFF3D71)
                        .count());
        assertTrue(presenter.panel().elements().stream()
                .filter(HudText.class::isInstance)
                .map(HudText.class::cast)
                .anyMatch(text -> text.value().contains("CORRIDOR PARTIAL")));
    }

    private static PlayerFrame frame(long tick, WorldVector position) {
        return new PlayerFrame(tick, 0.05F, position, WorldVector.ZERO, 0.0F, 0.0F, true, false, false);
    }
}
