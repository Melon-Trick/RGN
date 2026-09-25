package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgentState;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.engine.NavigationPlayback;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanSegment;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanStatus;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingCurve;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingOptimizer;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;

/** End-to-end ownership and action-contract checks for complete native motion routes. */
final class JavaMotionPlanTest {
    private JavaMotionPlanTest() {}

    static void run() {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        if (JavaBindingTestSuite.groundAvailable(sdk)) {
            streamedMotion(sdk);
            groundComfortRoom(sdk);
        }
        MotionPlanSegment retained = null;
        NavigationPlayback playback = null;
        try {
            try (NavigationEngine engine = sdk.createNavigationEngine()) {
                var left = engine.buildVolume(
                        new TriangleMesh(new float[0]),
                        VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)), 1));
                var right = engine.buildVolume(
                        new TriangleMesh(new float[0]),
                        VolumeConfig.defaults(new Bounds3(new Vec3(8, 0, 0), new Vec3(12, 4, 4)), 1));
                Vec3 takeoff = new Vec3(3.5F, 1.5F, 1.5F);
                Vec3 landing = new Vec3(8.5F, 1.5F, 1.5F);
                long actionId = NavigationActions.identifier("test.guided-departure");
                var constraint = new NavigationLinkConstraint(
                        NavigationTransitionMotion.GUIDED,
                        new Vec3(1, 0, 0),
                        new Vec3(1, 0, 0),
                        0.5F,
                        1,
                        4,
                        2,
                        Vec3.ZERO,
                        List.of(takeoff, new Vec3(6, 2, 2), landing));
                long link = engine.links()
                        .between(left, right)
                        .at(takeoff, landing)
                        .action(actionId)
                        .constraint(constraint)
                        .userData(23)
                        .traversalCost(3)
                        .bidirectional(false)
                        .add();
                var base = AgentProfile.defaults();
                var profile = new AgentProfile(
                        List.of(NavigationDomains.VOLUME),
                        List.of(actionId),
                        base.radius(),
                        base.height(),
                        base.maximumSpeed(),
                        base.maximumAcceleration(),
                        base.maximumDeceleration(),
                        base.maximumJerk(),
                        base.maximumTurnRateRadians(),
                        base.moveOnlyInFacingDirection());
                try (var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                    agent.navigate(new Vec3(0.5F, 1.5F, 1.5F), new Vec3(11.5F, 1.5F, 1.5F));
                    try (var plan = agent.motionPlan()) {
                        require(
                                plan.info().status() == MotionPlanStatus.COMPOSITE && plan.segmentCount() == 2,
                                "Engine capture must contain the complete provider route");
                        var departure = plan.departure(0).orElseThrow();
                        require(
                                departure.transition() == link
                                        && departure.action() == actionId
                                        && departure.userData() == 23
                                        && departure.traversalCost() == 3
                                        && departure.takeoff().equals(takeoff)
                                        && departure.landing().equals(landing)
                                        && departure.constraint().equals(constraint),
                                "the complete native action envelope must survive C/Java marshalling");
                        require(
                                departure.providerLink().isEmpty(),
                                "registered transitions have no provider-local identity");
                        require(plan.departure(1).isEmpty(), "the final segment must have no invented action");
                        retained = plan.segment(0);
                        require(
                                retained.plan().info().status() == MotionPlanStatus.CERTIFIED_PROVIDER,
                                "Engine Volume spans must expose native continuous certification in C/Java");
                        try (var last = plan.segment(1)) {
                            require(
                                    retained.info().hasDeparture()
                                            && !last.info().hasDeparture()
                                            && retained.info().provider() == departure.fromProvider()
                                            && last.info().provider() == departure.toProvider()
                                            && departure.pathPointIndex()
                                                    >= retained.info().lastPathPoint()
                                            && departure.pathPointIndex()
                                                    <= last.info().firstPathPoint(),
                                    "segment ranges and departure identities must agree");
                        }
                        try {
                            plan.sample(0);
                            throw new AssertionError("composite action sampled as a walkable curve");
                        } catch (NativeException expected) {
                            require(
                                    expected.status() == NativeStatus.NOT_READY,
                                    "composite sampling must fail explicitly");
                        }
                        try {
                            plan.segment(Long.MAX_VALUE).close();
                            throw new AssertionError("invalid segment index accepted");
                        } catch (NativeException expected) {
                            require(
                                    expected.status() == NativeStatus.INVALID_ARGUMENT,
                                    "segment access must be bounded");
                        }
                    }
                    require(retained.plan().segmentCount() == 1, "leaf must outlive parent capture");
                    engine.actions()
                            .register(NavigationActionTarget.ACTION, actionId, new NavigationActionPolicy(1, 9));
                    JavaActionTest.exercise(
                            sdk, engine, agent, NavigationActionTarget.TRANSITION, link, new Vec3(0.5F, 1.5F, 1.5F));
                    engine.actions().unregister(NavigationActionTarget.ACTION, actionId);
                    agent.navigate(new Vec3(0.5F, 1.5F, 1.5F), new Vec3(11.5F, 1.5F, 1.5F));
                    JavaActionTest.exercise(
                            sdk, engine, agent, NavigationActionTarget.ACTION, actionId, new Vec3(0.5F, 1.5F, 1.5F));
                    agent.navigate(new Vec3(0.5F, 1.5F, 1.5F), new Vec3(11.5F, 1.5F, 1.5F));
                    playback = agent.snapshotPlayback();
                }
            }
            var predicted = playback.update(
                    new MovementState(new Vec3(0.5F, 1.5F, 1.5F), Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP), 0.1F);
            require(
                    predicted.state() == NavigationEngineAgentState.MOVING
                            && predicted.movement().valid(),
                    "playback retains provider payloads after engine and agent destruction");
            try (var plan = playback.motionPlan()) {
                require(plan.segmentCount() == 2, "complete captured route survives owner destruction");
            }
            try (var path = retained.plan().sourcePath()) {
                require(path.pointCount() >= 2, "leaf must outlive Engine and source providers");
                require(
                        retained.plan()
                                .sample(0)
                                .position()
                                .equals(path.point(0).position()),
                        "certified Volume samples must remain available after Engine destruction");
            }
        } finally {
            if (playback != null) playback.close();
            if (retained != null) {
                retained.close();
            }
        }
        if (JavaBindingTestSuite.groundAvailable(sdk)) selectedGroundLinks(sdk);
    }

    private static void selectedGroundLinks(BeyondTheStars sdk) {
        var geometry = new TriangleMesh(new float[] {
            -3, -2, 0, -0.5F, 2, 0, -3, 2, 0, -3, -2, 0, -0.5F, -2, 0, -0.5F, 2, 0, 0.5F, -2, 0, 3, 2, 0, 0.5F, 2, 0,
            0.5F, -2, 0, 3, -2, 0, 3, 2, 0
        });
        try (var engine = sdk.createNavigationEngine()) {
            engine.buildGround(geometry, new Bounds3(new Vec3(-3, -2, -1), new Vec3(3, 2, 3)), groundFixtureConfig());
            var base = AgentProfile.defaults();
            var profile = new AgentProfile(
                    List.of(NavigationDomains.GROUND),
                    List.of(NavigationActions.GROUND_LINK),
                    base.radius(),
                    base.height(),
                    base.maximumSpeed(),
                    base.maximumAcceleration(),
                    base.maximumDeceleration(),
                    base.maximumJerk(),
                    base.maximumTurnRateRadians(),
                    base.moveOnlyInFacingDirection());
            try (var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                agent.navigate(new Vec3(-2, 0, 0), new Vec3(2, 0, 0));
                try (var plan = agent.motionPlan()) {
                    require(plan.segmentCount() == 2, "one generated Ground gap must split the native execution plan");
                    var action = plan.departure(0).orElseThrow();
                    var link = action.providerLink().orElseThrow();
                    require(
                            action.transition() == 0
                                    && action.fromProvider() == action.toProvider()
                                    && action.action() == NavigationActions.GROUND_LINK
                                    && link.domain() == NavigationDomains.GROUND
                                    && link.source() != 0
                                    && link.reference() != 0,
                            "Ground cell identity must survive the ABI without impersonating a registered transition");
                    try (var first = plan.segment(0);
                            var last = plan.segment(1);
                            var firstPath = first.plan().sourcePath();
                            var lastPath = last.plan().sourcePath();
                            var firstCorridor = firstPath.corridor(0);
                            var lastCorridor = lastPath.corridor(0)) {
                        require(
                                firstCorridor.info().source() == link.source()
                                        && lastCorridor.info().source() == link.source()
                                        && firstCorridor
                                                .cells(
                                                        0,
                                                        Math.toIntExact(firstCorridor
                                                                .info()
                                                                .cellCount()))
                                                .stream()
                                                .noneMatch(cell -> cell.transition())
                                        && lastCorridor
                                                .cells(
                                                        0,
                                                        Math.toIntExact(lastCorridor
                                                                .info()
                                                                .cellCount()))
                                                .stream()
                                                .noneMatch(cell -> cell.transition()),
                                "execution leaves must capture only continuous selected cells");
                    }
                }
                JavaActionTest.exercise(
                        sdk,
                        engine,
                        agent,
                        NavigationActionTarget.DOMAIN,
                        NavigationDomains.GROUND,
                        new Vec3(-2, 0, 0));
            }
        }
    }

    private static GroundNavigationConfig groundFixtureConfig() {
        var base = GroundNavigationConfig.defaults();
        // Deliberately small disconnected platforms: retain islands and explicitly enable links.
        return new GroundNavigationConfig(
                0.25F,
                0.1F,
                base.maximumWalkableSlopeDegrees(),
                1.8F,
                0.2F,
                0.25F,
                1.25F,
                3,
                2,
                base.maximumEdgeLength(),
                base.maximumEdgeError(),
                0,
                0,
                base.maximumVerticesPerPolygon(),
                base.detailSampleDistance(),
                base.detailSampleMaximumError(),
                base.spanMergeThreshold(),
                base.maximumTriangles(),
                base.maximumCellCount(),
                base.maximumPathPolygons(),
                base.maximumStraightPathPoints(),
                64,
                base.candidateLinkOversampling(),
                base.maximumCandidateLinks(),
                base.maximumRejectedLinkDiagnostics(),
                base.regionPartitioning());
    }

    private static void groundComfortRoom(BeyondTheStars sdk) {
        var geometry = new TriangleMesh(new float[] {
            0, 0, 0, 6, 4, 0, 0, 4, 0,
            0, 0, 0, 6, 0, 0, 6, 4, 0
        });
        try (var engine = sdk.createNavigationEngine()) {
            engine.buildGround(
                    geometry,
                    new Bounds3(new Vec3(0, 0, -1), new Vec3(6, 4, 3)),
                    GroundNavigationConfig.defaults().withMaximumGeneratedLinks(0));
            for (boolean reverse : new boolean[] {false, true}) {
                for (var curve : SmoothingCurve.values()) {
                    try (var agent = engine.agent(a -> a.smoothing(s -> s.curve(curve)
                            .optimizer(SmoothingOptimizer.COORDINATE_SEARCH)
                            .maximumKnotOffset(1.5F)
                            .preferredClearance(1)
                            .clearanceWeight(20)))) {
                        var start = new Vec3(1, .8F, 0);
                        var end = new Vec3(5, .8F, 0);
                        agent.navigate(reverse ? end : start, reverse ? start : end);
                        try (var plan = agent.motionPlan()) {
                            require(
                                    plan.info().status() == MotionPlanStatus.CERTIFIED_GROUND,
                                    "fluent Java comfort must build a certified native Ground plan");
                            require(
                                    plan.sample(plan.info().curve().length() * .5F)
                                                    .position()
                                                    .y()
                                            > 1.2F,
                                    "Java comfort must observe lateral room independently of height tolerance: "
                                            + plan.sample(plan.info().curve().length() * .5F)
                                                    .position()
                                            + " curve=" + plan.info().curve());
                        }
                    }
                }
            }
        }
    }

    private static void streamedMotion(BeyondTheStars sdk) {
        var geometry = new TriangleMesh(new float[] {
            0, 0, 0, 32, 16, 0, 0, 16, 0,
            0, 0, 0, 32, 0, 0, 32, 16, 0
        });
        var bounds = new Bounds3(new Vec3(0, 0, -1), new Vec3(32, 16, 3));
        var defaults = GroundStreamingConfig.defaults();
        var streaming = new GroundStreamingConfig(
                16,
                1,
                1,
                defaults.maximumTiles(),
                defaults.maximumInputTriangles(),
                defaults.maximumTriangleReferences(),
                false);
        MotionPlanSegment retained = null;
        NavigationPlayback playback = null;
        try {
            try (var engine = sdk.createNavigationEngine()) {
                engine.buildGroundStream(
                        geometry, bounds, GroundNavigationConfig.defaults().withMaximumGeneratedLinks(0), streaming);
                var profile = AgentProfile.defaults();
                try (var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                    agent.navigate(new Vec3(2, 8, 0), new Vec3(30, 8, 0));
                    try (var plan = agent.motionPlan();
                            var route = agent.route()) {
                        require(route.corridorCount() >= 2, "the test must actually traverse multiple snapshots");
                        require(
                                plan.segmentCount() == 1 && plan.info().status() == MotionPlanStatus.CERTIFIED_GROUND,
                                "Java must observe one certified native span across streamed storage seams: "
                                        + plan.segmentCount() + " " + plan.info() + " " + plan.diagnostics());
                        retained = plan.segment(0);
                    }
                    for (float x = 2; x <= 17; x += 0.5F) {
                        var state = new MovementState(
                                new Vec3(x, 8, 0),
                                new Vec3(profile.maximumSpeed(), 0, 0),
                                Vec3.ZERO,
                                new Vec3(1, 0, 0),
                                new Vec3(0, 0, 1));
                        var frame = agent.update(state, 0.1F);
                        require(frame.movement().valid(), "crossing storage seams must not clear the command");
                        if (x == 15.5F)
                            require(
                                    frame.movement().target().x() > 16,
                                    "native look-ahead must cross the tile boundary through Java");
                    }
                }
            }
            try (var source = retained.plan().sourcePath();
                    var first = source.corridor(0);
                    var second = source.corridor(1)) {
                require(
                        source.corridorCount() >= 2
                                && first.info().source() != second.info().source(),
                        "coalescing motion must preserve independently owned source identities after Engine destruction");
                require(
                        retained.plan().sample(14).position().x() > 15,
                        "the complete certified curve must survive its Engine and provider owners");
            }
        } finally {
            if (retained != null) retained.close();
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
