package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.NativeAbiLayoutTest;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.ArrayList;
import java.util.List;

/** Verifies Engine-wide cache accounting through Java, the C ABI and real Volume providers. */
final class JavaEngineCacheTest {
    private JavaEngineCacheTest() {}

    private static boolean canPrepare(BeyondTheStars sdk, AgentProfile profile, long bytes) {
        try (var engine = sdk.createNavigationEngine(
                        NavigationEngineConfig.defaults().withMaximumRetainedBytes(bytes));
                var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
            addRegion(engine, 0);
            agent.appendDestination(new Vec3(3.5F, 0.5F, 0.5F));
            // Reach accepted planning, not merely construction. Pre-acceptance allocation
            // refusal crosses the ABI as OUT_OF_MEMORY; the accepted query has a budget status.
            try {
                agent.navigate(new Vec3(0.5F, 0.5F, 0.5F), new Vec3(3.5F, 0.5F, 0.5F));
                return true;
            } catch (NativeException failure) {
                if (failure.status() == NativeStatus.BUDGET_EXCEEDED) return true;
                throw failure;
            }
        } catch (NativeException failure) {
            if (failure.status() == NativeStatus.BUDGET_EXCEEDED || failure.status() == NativeStatus.OUT_OF_MEMORY)
                return false;
            throw failure;
        }
    }

    static void run() {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        sharedVolumeSearch(sdk);
        sharedVolumeProjection(sdk);
        if (JavaBindingTestSuite.groundAvailable(sdk)) sharedGroundRetention(sdk);
        AgentProfile profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        // Include construction and request preparation peaks, not just steady bytes.
        long lower = 0;
        long registrationBudget = 1024 * 1024;
        require(canPrepare(sdk, profile, registrationBudget), "no-plan fixture must be constructible");
        while (lower < registrationBudget) {
            long middle = lower + (registrationBudget - lower) / 2;
            if (canPrepare(sdk, profile, middle)) registrationBudget = middle;
            else lower = middle + 1;
        }
        try (var noPlan = sdk.createNavigationEngine(
                        NavigationEngineConfig.defaults().withMaximumRetainedBytes(registrationBudget));
                var agent = noPlan.createAgent(profile, MovementControllerConfig.defaults())) {
            addRegion(noPlan, 0);
            agent.appendDestination(new Vec3(3.5F, 0.5F, 0.5F));
            long metadata = noPlan.runtimeStats().retainedPayloadBytes();
            try {
                agent.navigate(new Vec3(0.5F, 0.5F, 0.5F), new Vec3(3.5F, 0.5F, 0.5F));
                throw new AssertionError("Engine published a MotionPlan without retained admission");
            } catch (NativeException expected) {
                require(
                        expected.status() == NativeStatus.BUDGET_EXCEEDED,
                        "MotionPlan admission failure must cross the C/Java boundary intact");
            }
            require(
                    noPlan.runtimeStats().retainedPayloadBytes() == metadata,
                    "rejected queries must release partial admission");
        }
        long entryBytes = 0;
        long planBytes = 0;
        long[] expectedPlanBytes = new long[16];
        long metadataBytes;
        try (NavigationEngine calibration = sdk.createNavigationEngine();
                NavigationEngineAgent agent = calibration.createAgent(profile, MovementControllerConfig.defaults())) {
            addRegion(calibration, 0);
            addRegion(calibration, 10);
            metadataBytes = calibration.runtimeStats().retainedPayloadBytes();
            for (int index = 0; index < expectedPlanBytes.length; ++index) {
                float offset = (index % 2) * 10.0F;
                long cachedBefore = calibration.runtimeStats().cacheRetainedBytes();
                agent.navigate(
                        new Vec3(offset + 0.5F, 0.5F, 0.5F), new Vec3(offset + 2.5F + index / 32.0F, 0.5F, 0.5F));
                var stats = calibration.runtimeStats();
                entryBytes = Math.max(entryBytes, stats.cacheRetainedBytes() - cachedBefore);
                expectedPlanBytes[index] = stats.retainedPayloadBytes() - stats.cacheRetainedBytes() - metadataBytes;
                planBytes = Math.max(planBytes, expectedPlanBytes[index]);
            }
            require(entryBytes > 0, "calibration must retain a real Volume query");
        }
        NavigationEngineConfig defaults = NavigationEngineConfig.defaults();
        long budget = 2 * entryBytes;
        // Old destinations/token coexist with their replacement until request acceptance.
        // Match the C++ cache contract using measured native allocation, not a guessed margin.
        NavigationEngineConfig config = new NavigationEngineConfig(
                defaults.maximumDiagnosticRecords(),
                defaults.workerCount(),
                defaults.maximumQueuedJobs(),
                defaults.maximumCachedPaths(),
                budget + entryBytes,
                budget + planBytes + metadataBytes + NativeAbiLayoutTest.requestStagingBytes(),
                defaults.localRebuildPriority(),
                defaults.nearAgentPriorityBoost(),
                defaults.nearAgentDistance(),
                defaults.stationaryObstacleSpeed(),
                defaults.stationaryObstacleSeconds(),
                defaults.temporaryObstaclePadding());
        try (NavigationEngine engine = sdk.createNavigationEngine(config)) {
            List<NavigationRegion> regions = List.of(addRegion(engine, 0), addRegion(engine, 10));
            try (NavigationEngineAgent agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                // Keep graph metadata fixed while distinct queries compete for the shared cache budget.
                for (int index = 0; index < 16; ++index) {
                    float offset = (index % 2) * 10.0F;
                    Vec3 start = new Vec3(offset + 0.5F, 0.5F, 0.5F);
                    Vec3 goal = new Vec3(offset + 2.5F + index / 32.0F, 0.5F, 0.5F);
                    agent.navigate(start, goal);
                    try (var path = agent.route()) {
                        var points = path.points();
                        require(points.size() >= 2, "cache pressure must preserve the returned route");
                        require(points.getLast().position().equals(goal), "cache pressure must preserve the goal");
                    }
                    var stats = engine.runtimeStats();
                    require(
                            stats.cacheRetainedBytes() > 0
                                    && stats.cacheRetainedBytes() <= budget
                                    && stats.retainedPayloadBytes()
                                            == stats.cacheRetainedBytes() + expectedPlanBytes[index] + metadataBytes,
                            "shared cache ceiling: query=" + index + " stats=" + stats
                                    + " cacheBudget=" + budget + " planBytes=" + planBytes
                                    + " metadataBytes=" + metadataBytes);
                }
                require(engine.runtimeStats().cacheEvictions() > 0, "pressure must reclaim regional cache entries");
            }
            for (NavigationRegion region : regions) engine.removeRegion(region);
            require(
                    engine.runtimeStats().cachedPaths() == 0
                            && engine.runtimeStats().cacheRetainedBytes() == 0,
                    "region removal must release native retained payload");
        }
    }

    private static void sharedGroundRetention(BeyondTheStars sdk) {
        var geometry = new TriangleMesh(new float[] {
            -4, -4, 0, 4, 4, 0, -4, 4, 0,
            -4, -4, 0, 4, -4, 0, 4, 4, 0
        });
        var bounds = new Bounds3(new Vec3(-4, -4, -1), new Vec3(4, 4, 3));
        long bakedBytes;
        long bakedMetadata;
        try (var engine = sdk.createNavigationEngine()) {
            var region = engine.buildGround(geometry, bounds, GroundNavigationConfig.defaults());
            bakedBytes = engine.runtimeStats().retainedPayloadBytes();
            require(bakedBytes > 0, "direct Ground builds must charge baked data and query pools");
            engine.removeRegion(region);
            bakedMetadata = engine.runtimeStats().retainedPayloadBytes();
            require(bakedMetadata < bakedBytes, "removal must release the baked payload");
        }
        try (var engine = sdk.createNavigationEngine(
                NavigationEngineConfig.defaults().withMaximumRetainedBytes(bakedBytes - 1))) {
            try {
                engine.buildGround(geometry, bounds, GroundNavigationConfig.defaults());
                throw new AssertionError("direct Ground build ignored retained-payload budget");
            } catch (NativeException expected) {
                require(
                        expected.status() == NativeStatus.BUDGET_EXCEEDED,
                        "baked-mesh admission must preserve the native budget status through Java");
            }
            require(
                    engine.runtimeStats().retainedPayloadBytes() <= bakedMetadata,
                    "rejected baked payload may retain only empty writer metadata capacity");
        }
        long bytes;
        long removedMetadata;
        try (var engine = sdk.createNavigationEngine()) {
            var stream = engine.buildGroundStream(
                    geometry, bounds, GroundNavigationConfig.defaults(), GroundStreamingConfig.defaults());
            bytes = engine.runtimeStats().retainedPayloadBytes();
            require(
                    bytes > 0 && engine.runtimeStats().cacheRetainedBytes() == 0,
                    "Ground captures must be counted independently of query caches");
            engine.removeRegion(stream.region());
            removedMetadata = engine.runtimeStats().retainedPayloadBytes();
            require(removedMetadata < bytes, "Ground region removal must release its native reservation");
            require(4 * removedMetadata < bytes, "metadata headroom must not admit a second stream");
        }
        try (var engine = sdk.createNavigationEngine(
                NavigationEngineConfig.defaults().withMaximumRetainedBytes(bytes + 4 * removedMetadata))) {
            var first = engine.buildGroundStream(
                    geometry, bounds, GroundNavigationConfig.defaults(), GroundStreamingConfig.defaults());
            try {
                engine.buildGroundStream(
                        geometry, bounds, GroundNavigationConfig.defaults(), GroundStreamingConfig.defaults());
                throw new AssertionError("shared Ground retention budget ignored");
            } catch (NativeException expected) {
                require(
                        expected.status() == NativeStatus.BUDGET_EXCEEDED,
                        "capture rejection must expose the native budget cause through Java");
            }
            require(
                    engine.runtimeStats().retainedPayloadBytes() == bytes,
                    "failed capture must not leak a reservation or destroy the first source");
            engine.removeRegion(first.region());
            require(
                    engine.runtimeStats().retainedPayloadBytes() == removedMetadata,
                    "the final native owner must release the shared budget");
        }
    }

    private static void sharedVolumeProjection(BeyondTheStars sdk) {
        var bounds = new Bounds3(new Vec3(0, 0, 0), new Vec3(32, 32, 32));
        var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        var occupied = new ArrayList<VoxelCoordinate>();
        for (int z = 4; z < 28; ++z)
            for (int y = 4; y < 28; ++y) for (int x = 4; x < 28; ++x) occupied.add(new VoxelCoordinate(x, y, z));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var engine = sdk.createNavigationEngine(
                        NavigationEngineConfig.defaults().withMaximumRetainedBytes(32_768));
                var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
            volume.replaceOccupied(bounds, occupied);
            engine.addVolume(volume);
            // Include the retained waypoint block/map in the baseline, not only the agent shell.
            agent.appendDestination(new Vec3(16.5F, 16.5F, 16.5F));
            long metadata = engine.runtimeStats().retainedPayloadBytes();
            var blocked = new Vec3(16.5F, 16.5F, 16.5F);
            try {
                agent.navigate(blocked, blocked);
                throw new AssertionError("blocked endpoint projection bypassed the shared Engine quota");
            } catch (NativeException expected) {
                require(
                        expected.status() == NativeStatus.BUDGET_EXCEEDED
                                && expected.getMessage().contains("volume projection scratch"),
                        "C/Java must expose projection admission failure, not a later search or plan failure");
            }
            require(
                    engine.runtimeStats().retainedPayloadBytes() == metadata,
                    "failed endpoint projection must release all shared scratch");
        }
    }

    private static void sharedVolumeSearch(BeyondTheStars sdk) {
        var bounds = new Bounds3(new Vec3(0, 0, 0), new Vec3(128, 4, 128));
        var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        for (long bytes : new long[] {32_768, 8_388_608}) {
            try (var engine = sdk.createNavigationEngine(
                            NavigationEngineConfig.defaults().withMaximumRetainedBytes(bytes));
                    var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                engine.buildVolume(new TriangleMesh(new float[0]), VolumeConfig.defaults(bounds, 1));
                // Request intent remains after a failed query; its queue storage is not scratch.
                agent.appendDestination(new Vec3(126.5F, 1.5F, 126.5F));
                long metadata = engine.runtimeStats().retainedPayloadBytes();
                try {
                    agent.navigate(new Vec3(1.5F, 1.5F, 1.5F), new Vec3(126.5F, 1.5F, 126.5F));
                    require(bytes != 32_768, "Volume search must not bypass the shared Engine quota");
                    try (var path = agent.route()) {
                        require(path.pointCount() >= 2, "admitted Volume query must publish its route");
                    }
                } catch (NativeException expected) {
                    require(
                            bytes == 32_768
                                    && expected.status() == NativeStatus.BUDGET_EXCEEDED
                                    && expected.getMessage().contains("volume search scratch"),
                            "C/Java must expose a Volume search refusal, not a later plan admission failure");
                    require(
                            engine.runtimeStats().retainedPayloadBytes() == metadata,
                            "failed Volume search must release all shared scratch: before=" + metadata + ", after="
                                    + engine.runtimeStats().retainedPayloadBytes());
                }
            }
        }
    }

    private static NavigationRegion addRegion(NavigationEngine engine, float offset) {
        Bounds3 bounds = new Bounds3(new Vec3(offset, 0, 0), new Vec3(offset + 4, 4, 4));
        return engine.buildVolume(new TriangleMesh(new float[0]), VolumeConfig.defaults(bounds, 1.0F));
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
