package fr.vriege.beyondthestar.platform.minecraft.navigation.config;

import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundRegionPartitioning;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.MinecraftNavigationCoordinates;
import fr.vriege.beyondthestar.platform.minecraft.world.coordinate.NavigationVector;
import java.util.List;

/** Maps the live Minecraft player envelope and physics onto native navigation profiles. */
public final class MinecraftNavigationProfile {
    private MinecraftNavigationProfile() {}

    /** Uses the same configured native following tolerances in live sessions and replays. */
    public static MovementControllerConfig controller(MinecraftNavigationSettings.Following settings) {
        return new MovementControllerConfig(
                settings.waypointTolerance(), settings.lookAheadDistance(), settings.slowdownDistance());
    }

    public static GroundNavigationConfig ground(PlayerFrame frame) {
        return ground(frame, MinecraftNavigationSettings.defaults());
    }

    public static GroundNavigationConfig ground(PlayerFrame frame, MinecraftNavigationSettings settings) {
        MovementPhysics physics = MovementPhysics.from(frame.movementCapabilities());
        float agentRadius = (float) frame.collisionEnvelope().radius();
        MinecraftNavigationSettings.GroundMesh mesh = settings.groundMesh();
        MinecraftNavigationSettings.Query query = settings.query();
        return new GroundNavigationConfig(
                        mesh.cellSize(),
                        mesh.cellHeight(),
                        mesh.maximumWalkableSlopeDegrees(),
                        (float) frame.collisionEnvelope().height(),
                        agentRadius,
                        (float) physics.maximumStepHeight(),
                        (float) physics.maximumJumpRise(),
                        (float) physics.maximumJumpDistance(),
                        (float) physics.maximumFallDistance(),
                        mesh.maximumEdgeLength(),
                        mesh.maximumEdgeError(),
                        mesh.minimumRegionSize(),
                        mesh.mergedRegionSize(),
                        mesh.maximumVerticesPerPolygon(),
                        mesh.detailSampleDistance(),
                        mesh.detailSampleMaximumError(),
                        mesh.spanMergeThreshold(),
                        mesh.maximumTriangles(),
                        mesh.maximumCellCount(),
                        query.maximumPathPolygons(),
                        query.maximumStraightPathPoints(),
                        mesh.maximumGeneratedLinks())
                .withRegionPartitioning(GroundRegionPartitioning.MONOTONE);
    }

    public static AgentProfile agent(GroundNavigationConfig config) {
        return agent(config, MinecraftNavigationSettings.defaults());
    }

    public static AgentProfile agent(GroundNavigationConfig config, MinecraftNavigationSettings settings) {
        MinecraftNavigationSettings.Agent agent = settings.agent();
        return new AgentProfile(
                List.of(NavigationDomains.GROUND),
                List.of(NavigationActions.GROUND_LINK),
                config.agentRadius(),
                config.agentHeight(),
                agent.maximumSpeed(),
                agent.maximumAcceleration(),
                agent.maximumDeceleration(),
                agent.maximumJerk(),
                agent.maximumTurnRateRadians(),
                agent.moveOnlyInFacingDirection());
    }

    /** Builds the canonical query shared by the live client and offline replay runner. */
    public static PathQuery query(PlayerFrame start, WorldGeometry geometry, GroundNavigationConfig config) {
        return query(start, geometry, config, MinecraftNavigationSettings.defaults());
    }

    public static PathQuery query(
            PlayerFrame start,
            WorldGeometry geometry,
            GroundNavigationConfig config,
            MinecraftNavigationSettings settings) {
        MinecraftNavigationSettings.Query query = settings.query();
        NavigationVector queryStart = MinecraftNavigationCoordinates.toNavigation(start.position());
        NavigationVector queryGoal = MinecraftNavigationCoordinates.toNavigation(geometry.planningTarget());
        return PathQuery.between(
                        new fr.vriege.beyondthestar.geometry.Vec3(
                                (float) queryStart.x(), (float) queryStart.y(), (float) queryStart.z()),
                        new fr.vriege.beyondthestar.geometry.Vec3(
                                (float) queryGoal.x(), (float) queryGoal.y(), (float) queryGoal.z()))
                .withAgentRadius(config.agentRadius())
                .withClearance(config.agentRadius() + query.preferredWallMargin(), query.clearanceWeight())
                .withSmoothing(query.smoothingIterations())
                .withPartialResults(!geometry.finalTarget())
                .withMaximumExpandedNodes(query.maximumExpandedNodes());
    }
}
