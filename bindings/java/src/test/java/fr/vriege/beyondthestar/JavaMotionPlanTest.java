package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.engine.NavigationTransitionMotion;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanSegment;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanStatus;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;

/** End-to-end ownership and action-contract checks for complete native motion routes. */
final class JavaMotionPlanTest {
    private JavaMotionPlanTest() {}

    static void run() {
        BeyondTheStars sdk = BeyondTheStars.loadDefault();
        MotionPlanSegment retained = null;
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
                        require(plan.departure(1).isEmpty(), "the final segment must have no invented action");
                        retained = plan.segment(0);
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
                }
            }
            try (var path = retained.plan().sourcePath()) {
                require(path.pointCount() >= 2, "leaf must outlive Engine and source providers");
            }
        } finally {
            if (retained != null) {
                retained.close();
            }
        }
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
