package fr.vriege.beyondthestar.platform.minecraft.replay;

import fr.vriege.beyondthestar.BeyondTheStars;
import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.engine.NavigationRegion;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugLink;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugPolygon;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlan;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.diagnostics.model.NavigationReplayCase;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.navigation.following.MinecraftMotionPlanMapper;
import fr.vriege.beyondthestar.platform.minecraft.navigation.session.GroundNavigationSession;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import java.util.ArrayList;
import java.util.Comparator;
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

    private NavigationReplayResult run(NavigationReplayCase replayCase, GroundNavigationSession session) {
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
                                MinecraftNavigationProfile.controller(
                                        replayCase.settings().following()))) {
                    agent.navigate(MinecraftNavigationProfile.query(
                            replayCase.playerFrame(), geometry, config, replayCase.settings()));
                    try (NavigationPath path = agent.route();
                            MotionPlan plan = agent.motionPlan()) {
                        var segments = MinecraftMotionPlanMapper.segments(
                                plan, replayCase.playerFrame().movementCapabilities());
                        return new NavigationReplayResult(
                                true,
                                "SUCCESS",
                                "route found",
                                geometry.triangleCount(),
                                info.polygonCount(),
                                info.generatedLinkCount(),
                                path.pointCount(),
                                segments.size(),
                                prepared.cacheHit(),
                                buildMilliseconds,
                                elapsedMilliseconds(queryStarted));
                    }
                }
            } catch (RuntimeException | LinkageError failure) {
                GroundDebugSnapshot debug = prepared.navigation().captureGroundDebug(prepared.region());
                return failure(
                        failure,
                        debugSummary(debug) + monolithicDiagnostic(replayCase, geometry, config),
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

    private String monolithicDiagnostic(
            NavigationReplayCase replayCase, WorldGeometry geometry, GroundNavigationConfig config) {
        float[] triangles = MinecraftNavigationCoordinates.toNavigationTriangleSoup(geometry.triangles());
        Bounds3 bounds = new Bounds3(nativePoint(geometry.minimum()), nativePoint(geometry.maximum()));
        try (NavigationEngine engine = sdk.createNavigationEngine()) {
            engine.actions()
                    .register(NavigationActionTarget.DOMAIN, NavigationDomains.GROUND, NavigationActionPolicy.DEFAULT);
            NavigationRegion region = engine.geometry().ground(new TriangleMesh(triangles), bounds, config);
            try {
                try (NavigationEngineAgent agent = engine.createAgent(
                        MinecraftNavigationProfile.agent(config, replayCase.settings()),
                        MovementControllerConfig.defaults())) {
                    agent.navigate(MinecraftNavigationProfile.query(
                            replayCase.playerFrame(), geometry, config, replayCase.settings()));
                    try (NavigationPath path = agent.route()) {
                        return ", monolithic=success(" + path.pointCount() + " points)";
                    }
                }
            } catch (RuntimeException | LinkageError failure) {
                String message = failure.getMessage();
                GroundDebugSnapshot debug = engine.captureGroundDebug(region);
                return ", monolithic=failed("
                        + (message == null ? failure.getClass().getSimpleName() : message)
                        + debugSummary(debug)
                        + ")";
            }
        } catch (RuntimeException | LinkageError failure) {
            String message = failure.getMessage();
            return ", monolithic=failed("
                    + (message == null ? failure.getClass().getSimpleName() : message) + ")";
        }
    }

    private static Vec3 nativePoint(fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector point) {
        return new Vec3((float) point.x(), (float) point.z(), (float) point.y());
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
        Vec3 frontierPoint = debug.polygons().stream()
                .filter(GroundDebugPolygon::frontier)
                .min(Comparator.comparingDouble(polygon -> squaredDistance(center(polygon), debug.queryGoal())))
                .map(NavigationReplayRunner::center)
                .orElse(null);
        String frontier = frontierPoint == null ? "" : ", frontier=" + frontierPoint;
        String nearestLink = frontierPoint == null
                ? ""
                : debug.links().stream()
                        .min(Comparator.comparingDouble(link -> linkDistance(link, frontierPoint)))
                        .map(link -> ", nearest-link=" + link)
                        .orElse("");
        String nearestRejectedLink = frontierPoint == null
                ? ""
                : debug.links().stream()
                        .filter(link -> !link.attachmentKnown() || !link.startAttached() || !link.endAttached())
                        .min(Comparator.comparingDouble(link -> linkDistance(link, frontierPoint)))
                        .map(link -> ", nearest-rejected-link=" + link)
                        .orElse("");
        long nearbyUpLinks = frontierPoint == null
                ? 0L
                : debug.links().stream()
                        .filter(link -> link.startAttached() && link.endAttached())
                        .filter(link -> squaredDistance(link.start(), frontierPoint) <= 4.0)
                        .filter(link -> link.end().z() > link.start().z() + 0.5F)
                        .count();
        long nearbyDownLinks = frontierPoint == null
                ? 0L
                : debug.links().stream()
                        .filter(link -> link.startAttached() && link.endAttached())
                        .filter(link -> squaredDistance(link.start(), frontierPoint) <= 4.0)
                        .filter(link -> link.end().z() < link.start().z() - 0.5F)
                        .count();
        long nearbyRejectedLinks = frontierPoint == null
                ? 0L
                : debug.links().stream()
                        .filter(link -> !link.attachmentKnown() || !link.startAttached() || !link.endAttached())
                        .filter(link -> linkDistance(link, frontierPoint) <= 4.0)
                        .count();
        return " · state="
                + debug.queryState()
                + ", explored="
                + explored
                + ", frontiers="
                + frontiers
                + ", attached-links="
                + attachedLinks
                + frontier
                + nearestLink
                + nearestRejectedLink
                + ", nearby-up-links="
                + nearbyUpLinks
                + ", nearby-down-links="
                + nearbyDownLinks
                + ", nearby-rejected-links="
                + nearbyRejectedLinks;
    }

    private static double linkDistance(GroundDebugLink link, Vec3 point) {
        return Math.min(squaredDistance(link.start(), point), squaredDistance(link.end(), point));
    }

    private static double squaredDistance(Vec3 first, Vec3 second) {
        double x = first.x() - second.x();
        double y = first.y() - second.y();
        double z = first.z() - second.z();
        return x * x + y * y + z * z;
    }

    private static Vec3 center(GroundDebugPolygon polygon) {
        float x = 0.0F;
        float y = 0.0F;
        float z = 0.0F;
        for (Vec3 vertex : polygon.vertices()) {
            x += vertex.x();
            y += vertex.y();
            z += vertex.z();
        }
        float scale = 1.0F / polygon.vertices().size();
        return new Vec3(x * scale, y * scale, z * scale);
    }

    private static double elapsedMilliseconds(long started) {
        return (System.nanoTime() - started) / 1_000_000.0;
    }
}
