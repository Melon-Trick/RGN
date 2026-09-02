package fr.vriege.beyondthestar.platform.minecraft.replay;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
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
            return new NavigationReplayResult(
                    false,
                    failure.getClass().getName(),
                    failure.getMessage() == null ? failure.getClass().getSimpleName() : failure.getMessage(),
                    geometry.triangleCount(),
                    0L,
                    0L,
                    0L,
                    elapsedMilliseconds(buildStarted),
                    0.0);
        }
    }

    private static Vec3 nativeVector(fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector value) {
        NavigationVector converted = MinecraftNavigationCoordinates.toNavigation(value);
        return new Vec3((float) converted.x(), (float) converted.y(), (float) converted.z());
    }

    private static double elapsedMilliseconds(long started) {
        return (System.nanoTime() - started) / 1_000_000.0;
    }
}
