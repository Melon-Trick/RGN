package fr.vriege.beyondthestar.platform.minecraft.replay;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugPolygon;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.navigation.session.GroundNavigationSession;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Replays captured geometry through the same Engine facade and profile as the live client. */
public final class NavigationReplayRunner {
    private final BeyondTheStars sdk;

    public NavigationReplayRunner(BeyondTheStars sdk) {
        this.sdk = Objects.requireNonNull(sdk, "sdk");
    }

    public NavigationReplayResult run(NavigationReplayCase replayCase) {
        return run(replayCase, 1).getFirst();
    }

    public List<NavigationReplayResult> run(NavigationReplayCase replayCase, int repetitions) {
        Objects.requireNonNull(replayCase, "replayCase");
        if (repetitions <= 0) {
            throw new IllegalArgumentException("repetitions must be positive");
        }
        if (!NavigationReplayCase.MINECRAFT_GROUND_PROFILE.equals(replayCase.profile())) {
            throw new IllegalArgumentException("unsupported replay profile: " + replayCase.profile());
        }
        List<NavigationReplayResult> results = new ArrayList<>(repetitions);
        try (GroundNavigationSession session = new GroundNavigationSession(sdk)) {
            for (int repetition = 0; repetition < repetitions; ++repetition) {
                results.add(run(replayCase, session));
            }
        }
        return List.copyOf(results);
    }

    private static NavigationReplayResult run(NavigationReplayCase replayCase, GroundNavigationSession session) {
        WorldGeometry geometry = replayCase.geometry();
        long buildStarted = System.nanoTime();
        try {
            GroundNavigationSession.PreparedGroundRegion prepared =
                    session.prepare(geometry, replayCase.playerFrame(), replayCase.settings());
            double buildMilliseconds = elapsedMilliseconds(buildStarted);
            GroundNavigationConfig config = prepared.config();
            GroundNavigationInfo info = prepared.info();
            long queryStarted = System.nanoTime();
            try {
                try (NavigationEngineAgent agent = prepared.navigation()
                        .createAgent(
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
                                prepared.cacheHit(),
                                buildMilliseconds,
                                elapsedMilliseconds(queryStarted));
                    }
                }
            } catch (RuntimeException | LinkageError failure) {
                GroundDebugSnapshot debug = prepared.navigation().captureGroundDebug(prepared.region());
                return failure(
                        failure,
                        debugSummary(debug),
                        geometry.triangleCount(),
                        info.polygonCount(),
                        info.generatedLinkCount(),
                        prepared.cacheHit(),
                        buildMilliseconds,
                        elapsedMilliseconds(queryStarted));
            }
        } catch (RuntimeException | LinkageError failure) {
            return failure(
                    failure, "", geometry.triangleCount(), 0L, 0L, false, elapsedMilliseconds(buildStarted), 0.0);
        }
    }

    private static NavigationReplayResult failure(
            Throwable failure,
            String diagnosticSuffix,
            int triangleCount,
            long polygonCount,
            long generatedLinkCount,
            boolean cacheHit,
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
                cacheHit,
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

    private static double elapsedMilliseconds(long started) {
        return (System.nanoTime() - started) / 1_000_000.0;
    }
}
