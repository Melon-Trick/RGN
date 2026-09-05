package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineConfig;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.ArrayList;
import java.util.List;

/** Verifies Engine-wide cache accounting through Java, the C ABI and real Volume providers. */
final class JavaEngineCacheTest {
    private JavaEngineCacheTest() {}

    static void run() {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        AgentProfile profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.VOLUME));
        long entryBytes;
        try (NavigationEngine calibration = sdk.createNavigationEngine();
                NavigationEngineAgent agent = calibration.createAgent(profile, MovementControllerConfig.defaults())) {
            addRegion(calibration, 0);
            agent.navigate(new Vec3(0.5F, 0.5F, 0.5F), new Vec3(3.5F, 0.5F, 0.5F));
            entryBytes = calibration.runtimeStats().cacheRetainedBytes();
            require(entryBytes > 0, "calibration must retain a real Volume query");
        }
        NavigationEngineConfig defaults = NavigationEngineConfig.defaults();
        long budget = 2 * entryBytes;
        NavigationEngineConfig config = new NavigationEngineConfig(
                defaults.maximumDiagnosticRecords(),
                defaults.workerCount(),
                defaults.maximumQueuedJobs(),
                defaults.maximumCachedPaths(),
                budget,
                defaults.localRebuildPriority(),
                defaults.nearAgentPriorityBoost(),
                defaults.nearAgentDistance(),
                defaults.stationaryObstacleSpeed(),
                defaults.stationaryObstacleSeconds(),
                defaults.temporaryObstaclePadding());
        try (NavigationEngine engine = sdk.createNavigationEngine(config);
                NavigationEngineAgent agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
            List<NavigationRegion> regions = new ArrayList<>(16);
            for (int index = 0; index < 16; ++index) {
                float offset = index * 10.0F;
                regions.add(addRegion(engine, offset));
                Vec3 start = new Vec3(offset + 0.5F, 0.5F, 0.5F);
                Vec3 goal = new Vec3(offset + 3.5F, 0.5F, 0.5F);
                agent.navigate(start, goal);
                try (var path = agent.route()) {
                    var points = path.points();
                    require(points.size() >= 2, "cache pressure must preserve the returned route");
                    require(points.getLast().position().equals(goal), "cache pressure must preserve the goal");
                }
                var stats = engine.runtimeStats();
                require(
                        stats.cacheRetainedBytes() > 0 && stats.cacheRetainedBytes() <= budget,
                        "all Java regions must share the configured native byte ceiling");
            }
            require(engine.runtimeStats().cacheEvictions() > 0, "pressure must reclaim regional cache entries");
            for (NavigationRegion region : regions) engine.removeRegion(region);
            require(
                    engine.runtimeStats().cachedPaths() == 0
                            && engine.runtimeStats().cacheRetainedBytes() == 0,
                    "region removal must release native retained payload");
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
