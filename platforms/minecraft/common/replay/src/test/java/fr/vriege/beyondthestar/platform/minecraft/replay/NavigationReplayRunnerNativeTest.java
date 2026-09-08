package fr.vriege.beyondthestar.platform.minecraft.replay;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assertions.fail;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.navigation.bootstrap.NativeLibraryBootstrap;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.navigation.session.GroundNavigationQuery;
import fr.vriege.beyondthestar.platform.minecraft.navigation.session.GroundNavigationSession;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CancellationException;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;
import org.junit.jupiter.api.Tag;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

/** Real Engine replays; injected publication metadata isolates the bounded retry contract. */
@Tag("native")
final class NavigationReplayRunnerNativeTest {
    @Test
    void successfulReplaySeparatesNativeQueryFromSnapshots() {
        var clock = new AtomicLong();
        var runner = new NavigationReplayRunner(NativeLibraryBootstrap.load(), () -> clock.getAndAdd(1_000_000));
        var results = runner.run(fixture(false), 3);
        for (var result : results) {
            assertTrue(result.succeeded(), result.message());
            assertTrue(result.pathPointCount() >= 2);
            assertTrue(result.motionSegmentCount() > 0);
            assertEquals(1, result.queryAttempts());
            assertEquals(1.0, result.buildMilliseconds());
            assertEquals(1.0, result.queryMilliseconds());
            assertEquals(1.0, result.snapshotMilliseconds());
            assertEquals(0.0, result.diagnosticMilliseconds());
        }
        assertFalse(results.getFirst().cacheHit());
        assertTrue(results.getLast().cacheHit());
    }

    @Test
    void unreachableReplayKeepsDiagnosticsOutOfQueryTime() {
        var clock = new AtomicLong();
        var result = new NavigationReplayRunner(NativeLibraryBootstrap.load(), () -> clock.getAndAdd(1_000_000))
                .run(fixture(true));
        assertFalse(result.succeeded());
        assertEquals(2, result.queryAttempts(), result.message());
        assertEquals(2.0, result.buildMilliseconds());
        assertEquals(2.0, result.queryMilliseconds());
        assertEquals(0.0, result.snapshotMilliseconds());
        assertEquals(1.0, result.diagnosticMilliseconds());
        assertTrue(result.message().contains("monolithic=failed("), result.message());
        assertEquals(0, result.pathPointCount());
    }

    @ParameterizedTest
    @ValueSource(floats = {0.8F, 0.9F, 1.0F, 1.1F})
    void narrowPassageBecomesReachableWithClientPolicy(float width) {
        var replay = narrowFixture(width, 8);
        var clock = new AtomicLong();
        var result =
                new NavigationReplayRunner(NativeLibraryBootstrap.load(), () -> clock.getAndAdd(1_000_000)).run(replay);
        assertTrue(result.succeeded(), result.message());
        // Background publication can finish before navigate starts; both schedules are valid.
        assertTrue(result.queryAttempts() == 1 || result.queryAttempts() == 2);
        assertEquals((double) result.queryAttempts(), result.buildMilliseconds());
        assertEquals((double) result.queryAttempts(), result.queryMilliseconds());
        assertEquals(1.0, result.snapshotMilliseconds());
        assertEquals(0.0, result.diagnosticMilliseconds(), "success must not use a monolithic fallback");
        assertTrue(result.pathPointCount() >= 2);
    }

    @Test
    void refinedStreamingMatchesMonolithicBeforeAndAfterLocalEdit() {
        var sdk = NativeLibraryBootstrap.load();
        try (var session = new GroundNavigationSession(sdk)) {
            long previousRevision = 0;
            for (float center : new float[] {8, 10}) {
                var replay = narrowFixture(1.0F, center);
                var initial = session.prepare(replay.geometry(), replay.playerFrame(), replay.settings());
                var refined = session.prepare(replay.geometry(), replay.playerFrame(), replay.settings());
                assertTrue(initial.streaming().revision() > previousRevision);
                assertEquals(0, refined.streaming().pendingRefinementCount());
                previousRevision = refined.streaming().revision();
                double streamedLength = validPathLength(refined.navigation(), refined.config(), replay, center);
                try (var monolithic = sdk.createNavigationEngine()) {
                    monolithic
                            .actions()
                            .register(
                                    NavigationActionTarget.DOMAIN,
                                    NavigationDomains.GROUND,
                                    NavigationActionPolicy.DEFAULT.withLandingSupport(true));
                    monolithic
                            .geometry()
                            .ground(
                                    new TriangleMesh(MinecraftNavigationCoordinates.toNavigationTriangleSoup(
                                            replay.geometry().triangles())),
                                    new Bounds3(new Vec3(0, 0, -1), new Vec3(16, 16, 4)),
                                    refined.config());
                    double monolithicLength = validPathLength(monolithic, refined.config(), replay, center);
                    assertEquals(monolithicLength, streamedLength, 0.01, "same fine geometry, profile and settings");
                }
                if (center == 8) {
                    assertEquals(10.0, streamedLength, 0.01);
                } else {
                    assertTrue(streamedLength > 10.0, "the edited bridge must change the path");
                }
            }
        }
    }

    private static double validPathLength(
            NavigationEngine engine, GroundNavigationConfig config, NavigationReplayCase replay, float bridgeCenter) {
        try (var agent = engine.createAgent(
                MinecraftNavigationProfile.agent(config, replay.settings()),
                MinecraftNavigationProfile.controller(replay.settings().following()))) {
            agent.navigate(MinecraftNavigationProfile.query(
                    replay.playerFrame(), replay.geometry(), config, replay.settings()));
            try (var path = agent.route();
                    var plan = agent.motionPlan()) {
                assertTrue(path.pointCount() >= 2);
                for (long segment = 0; segment < plan.segmentCount(); segment++) {
                    try (var leaf = plan.segment(segment)) {
                        assertFalse(leaf.info().hasDeparture(), "the bridge must be crossed without an action");
                    }
                }
                var points = path.points();
                assertEquals(3.0F, points.getFirst().position().x(), 0.01F);
                assertEquals(13.0F, points.getLast().position().x(), 0.01F);
                for (int index = 1; index < points.size(); index++) {
                    var a = points.get(index - 1).position();
                    var b = points.get(index).position();
                    for (int sample = 0; sample <= 20; sample++) {
                        float t = sample / 20.0F;
                        float x = a.x() + (b.x() - a.x()) * t;
                        float y = a.y() + (b.y() - a.y()) * t;
                        assertTrue(x >= 0 && x <= 16 && y >= 0 && y <= 16);
                        assertTrue(
                                x <= 5 || x >= 11 || Math.abs(y - bridgeCenter) <= 0.5001F,
                                "a discrete chord must stay on the edited floor");
                        assertEquals(0.1F, a.z() + (b.z() - a.z()) * t, 0.001F);
                    }
                }
                return path.info().length();
            }
        }
    }

    @Test
    void successfulInitialQueryNeverRefines() {
        try (var session = new GroundNavigationSession(NativeLibraryBootstrap.load())) {
            var initial = prepare(session, 1);
            var outcome = GroundNavigationQuery.run(initial, () -> fail("unexpected refinement"), publication -> 42);
            assertSame(initial, outcome.prepared());
            assertEquals(42, outcome.value());
            assertNull(outcome.failure());
            assertEquals(1, outcome.attempts());
        }
    }

    @ParameterizedTest
    @ValueSource(booleans = {false, true})
    void pendingRefinementRetriesExactlyOnceAndRetainsFinalPublication(boolean secondFails) {
        try (var session = new GroundNavigationSession(NativeLibraryBootstrap.load())) {
            var initial = prepare(session, 1);
            var refined = prepare(session, 1); // Still pending: there must never be a third attempt.
            var calls = new AtomicInteger();
            var refinements = new AtomicInteger();
            var firstFailure = new IllegalStateException("coarse failure");
            var finalFailure = new IllegalArgumentException("refined failure");
            var outcome = GroundNavigationQuery.run(
                    initial,
                    () -> {
                        refinements.incrementAndGet();
                        return refined;
                    },
                    publication -> {
                        if (calls.getAndIncrement() == 0) {
                            assertSame(initial, publication);
                            throw firstFailure;
                        }
                        assertSame(refined, publication);
                        if (secondFails) {
                            throw finalFailure;
                        }
                        return 42;
                    });
            assertEquals(2, calls.get());
            assertEquals(1, refinements.get());
            assertEquals(2, outcome.attempts());
            assertSame(refined, outcome.prepared());
            if (secondFails) {
                assertSame(finalFailure, outcome.failure());
                assertNull(outcome.value());
            } else {
                assertNull(outcome.failure());
                assertEquals(42, outcome.value());
            }
        }
    }

    @Test
    void failureWithoutPendingRefinementIsPreserved() {
        try (var session = new GroundNavigationSession(NativeLibraryBootstrap.load())) {
            var initial = prepare(session, 0);
            var failure = new IllegalArgumentException("no corridor");
            var outcome = GroundNavigationQuery.run(initial, () -> fail("unexpected refinement"), publication -> {
                throw failure;
            });
            assertSame(failure, outcome.failure());
            assertEquals(1, outcome.attempts());
        }
    }

    @Test
    void cancellationAndLinkageErrorsNeverRefine() {
        try (var session = new GroundNavigationSession(NativeLibraryBootstrap.load())) {
            var initial = prepare(session, 1);
            var cancelled = new CancellationException("superseded");
            assertSame(
                    cancelled,
                    assertThrows(
                            CancellationException.class,
                            () -> GroundNavigationQuery.run(
                                    initial, () -> fail("unexpected refinement"), publication -> {
                                        throw cancelled;
                                    })));
            var linkage = new UnsatisfiedLinkError("missing symbol");
            assertSame(
                    linkage,
                    assertThrows(
                            UnsatisfiedLinkError.class,
                            () -> GroundNavigationQuery.run(
                                    initial, () -> fail("unexpected refinement"), publication -> {
                                        throw linkage;
                                    })));
        }
    }

    @Test
    void interruptedWorkerDoesNotStartQuery() {
        try (var session = new GroundNavigationSession(NativeLibraryBootstrap.load())) {
            var initial = prepare(session, 1);
            Thread.currentThread().interrupt();
            try {
                assertThrows(
                        CancellationException.class,
                        () -> GroundNavigationQuery.run(
                                initial, () -> fail("unexpected refinement"), publication -> fail("unexpected query")));
            } finally {
                Thread.interrupted();
            }
        }
    }

    @Test
    void refinementFailurePropagatesWithoutAnotherQuery() {
        try (var session = new GroundNavigationSession(NativeLibraryBootstrap.load())) {
            var initial = prepare(session, 1);
            var calls = new AtomicInteger();
            var failure = new IllegalStateException("refinement failed");
            assertSame(
                    failure,
                    assertThrows(
                            IllegalStateException.class,
                            () -> GroundNavigationQuery.run(
                                    initial,
                                    () -> {
                                        throw failure;
                                    },
                                    publication -> {
                                        calls.incrementAndGet();
                                        throw new IllegalArgumentException("no coarse corridor");
                                    })));
            assertEquals(1, calls.get());
        }
    }

    private static GroundNavigationSession.PreparedGroundRegion prepare(GroundNavigationSession session, long pending) {
        var replay = fixture(false);
        var p = session.prepare(replay.geometry(), replay.playerFrame(), replay.settings());
        var update = p.streaming();
        return new GroundNavigationSession.PreparedGroundRegion(
                p.navigation(),
                p.region(),
                p.info(),
                p.config(),
                p.worldTriangles(),
                new GroundStreamingUpdate(
                        update.revision(),
                        update.inputTriangleCount(),
                        update.activeTileCount(),
                        update.unchangedTileCount(),
                        update.rebuiltTileCount(),
                        update.removedTileCount(),
                        pending,
                        update.partitionNanoseconds(),
                        update.coarseBuildNanoseconds(),
                        update.publicationNanoseconds(),
                        update.totalNanoseconds()),
                p.cacheHit());
    }

    private static NavigationReplayCase narrowFixture(float width, float center) {
        var values = new ArrayList<Float>();
        rectangle(values, 0, 0, 5, 16);
        rectangle(values, 11, 0, 16, 16);
        rectangle(values, 5, center - width / 2, 11, center + width / 2);
        float[] triangles = new float[values.size()];
        for (int i = 0; i < triangles.length; i++) {
            triangles[i] = values.get(i);
        }
        var goal = new WorldVector(13, 0, 8);
        var geometry = new WorldGeometry(new WorldVector(0, -1, 0), new WorldVector(16, 4, 16), goal, true, triangles);
        var frame = new PlayerFrame(0, 0.05F, new WorldVector(3, 0, 8), WorldVector.ZERO, 0, 0, true, false, true);
        return new NavigationReplayCase(
                NavigationReplayCase.CURRENT_SCHEMA_VERSION,
                "narrow-passage-regression",
                NavigationReplayCase.MINECRAFT_GROUND_PROFILE,
                "navigate",
                "fixture",
                geometry,
                frame,
                goal,
                0.5,
                withoutGeneratedLinks());
    }

    private static MinecraftNavigationSettings withoutGeneratedLinks() {
        var defaults = MinecraftNavigationSettings.defaults();
        var g = defaults.groundMesh();
        var ground = new MinecraftNavigationSettings.GroundMesh(
                g.cellSize(),
                g.cellHeight(),
                g.maximumWalkableSlopeDegrees(),
                g.maximumEdgeLength(),
                g.maximumEdgeError(),
                g.minimumRegionSize(),
                g.mergedRegionSize(),
                g.maximumVerticesPerPolygon(),
                g.detailSampleDistance(),
                g.detailSampleMaximumError(),
                g.spanMergeThreshold(),
                g.maximumTriangles(),
                g.maximumCellCount(),
                0L);
        return new MinecraftNavigationSettings(
                defaults.capture(),
                ground,
                defaults.query(),
                defaults.agent(),
                defaults.following(),
                defaults.streaming(),
                defaults.recovery(),
                defaults.preview());
    }

    private static void rectangle(List<Float> values, float x1, float z1, float x2, float z2) {
        for (float value : new float[] {x1, 0, z1, x1, 0, z2, x2, 0, z2, x1, 0, z1, x2, 0, z2, x2, 0, z1}) {
            values.add(value);
        }
    }

    private static NavigationReplayCase fixture(boolean unreachable) {
        var goal = new WorldVector(unreachable ? 100 : 12, 0, 8);
        var geometry =
                new WorldGeometry(new WorldVector(0, -1, 0), new WorldVector(16, 4, 16), goal, true, new float[] {
                    0, 0, 0, 0, 0, 16, 16, 0, 16, 0, 0, 0, 16, 0, 16, 16, 0, 0
                });
        var frame = new PlayerFrame(0, 0.05F, new WorldVector(4, 0, 8), WorldVector.ZERO, 0, 0, true, false, true);
        return new NavigationReplayCase(
                NavigationReplayCase.CURRENT_SCHEMA_VERSION,
                "replay-regression",
                NavigationReplayCase.MINECRAFT_GROUND_PROFILE,
                "navigate",
                "fixture",
                geometry,
                frame,
                goal,
                0.5,
                MinecraftNavigationSettings.defaults());
    }
}
