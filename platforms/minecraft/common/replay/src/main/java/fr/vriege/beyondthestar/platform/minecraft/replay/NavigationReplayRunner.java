package fr.vriege.beyondthestar.platform.minecraft.replay;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugPolygon;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.NavigationVector;
import java.util.Objects;

/** Replays captured geometry through the same Engine facade and profile as the live client. */
public final class NavigationReplayRunner {
    private final BeyondTheStars sdk;

    public NavigationReplayRunner(BeyondTheStars sdk) {
        this.sdk = Objects.requireNonNull(sdk, "sdk");
    }

    public NavigationReplayResult run(NavigationReplayCase replayCase) {
        Objects.requireNonNull(replayCase, "replayCase");
        if (!NavigationReplayCase.MINECRAFT_GROUND_PROFILE.equals(replayCase.profile())) {
            throw new IllegalArgumentException("unsupported replay profile: " + replayCase.profile());
        }
        WorldGeometry geometry = replayCase.geometry();
        GroundNavigationConfig config =
                MinecraftNavigationProfile.ground(replayCase.playerFrame(), replayCase.settings());
        long buildStarted = System.nanoTime();
        try (NavigationEngine navigation = sdk.createNavigationEngine()) {
            NavigationRegion region = navigation.buildGround(
                    new TriangleMesh(MinecraftNavigationCoordinates.toNavigationTriangleSoup(geometry.triangles())),
                    new Bounds3(nativeVector(geometry.minimum()), nativeVector(geometry.maximum())),
                    config);
            double buildMilliseconds = elapsedMilliseconds(buildStarted);
            GroundNavigationInfo info = navigation.groundInfo(region);
            long queryStarted = System.nanoTime();
            try {
                try (NavigationEngineAgent agent = navigation.createAgent(
                        MinecraftNavigationProfile.agent(config, replayCase.settings()),
                        MovementControllerConfig.defaults())) {
                    agent.navigate(MinecraftNavigationProfile.query(
                            replayCase.playerFrame(), geometry, config, replayCase.settings()));
                    try (NavigationPath path = agent.route()) {
                        return new NavigationReplayResult(
                                true,
                                "SUCCESS",
                                "route found",
                                geometry.triangleCount(),
                                info.polygonCount(),
                                info.generatedLinkCount(),
                                path.pointCount(),
                                buildMilliseconds,
                                elapsedMilliseconds(queryStarted));
                    }
                }
            } catch (RuntimeException | LinkageError failure) {
                GroundDebugSnapshot debug = navigation.captureGroundDebug(region);
                return failure(
                        failure,
                        debugSummary(debug),
                        geometry.triangleCount(),
                        info.polygonCount(),
                        info.generatedLinkCount(),
                        buildMilliseconds,
                        elapsedMilliseconds(queryStarted));
            }
        } catch (RuntimeException | LinkageError failure) {
            return failure(failure, "", geometry.triangleCount(), 0L, 0L, elapsedMilliseconds(buildStarted), 0.0);
        }
    }

    private static NavigationReplayResult failure(
            Throwable failure,
            String diagnosticSuffix,
            int triangleCount,
            long polygonCount,
            long generatedLinkCount,
            double buildMilliseconds,
            double queryMilliseconds) {
        return new NavigationReplayResult(
                false,
                failure.getClass().getName(),
                (failure.getMessage() == null ? failure.getClass().getSimpleName() : failure.getMessage())
                        + diagnosticSuffix,
                triangleCount,
                polygonCount,
                generatedLinkCount,
                0L,
                buildMilliseconds,
                queryMilliseconds);
    }

    private static String debugSummary(GroundDebugSnapshot debug) {
        long explored =
                debug.polygons().stream().filter(GroundDebugPolygon::explored).count();
        long frontiers =
                debug.polygons().stream().filter(GroundDebugPolygon::frontier).count();
        long attachedLinks = debug.links().stream()
                .filter(link -> link.startAttached() && link.endAttached())
                .count();
        return " · state="
                + debug.queryState()
                + ", explored="
                + explored
                + ", frontiers="
                + frontiers
                + ", attached-links="
                + attachedLinks;
    }

    private static Vec3 nativeVector(fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector value) {
        NavigationVector converted = MinecraftNavigationCoordinates.toNavigation(value);
        return new Vec3((float) converted.x(), (float) converted.y(), (float) converted.z());
    }

    private static double elapsedMilliseconds(long started) {
        return (System.nanoTime() - started) / 1_000_000.0;
    }
}
