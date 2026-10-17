package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutAlgorithm;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalLayoutStatus;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalPlacementAlgorithm;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;

/** Geometry and refusal contracts through the stateless native FFM operation. */
final class JavaArrivalLayoutTest {
    private JavaArrivalLayoutTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = RGN.loadDefault();
        var bodies = new ArrayList<ArrivalLayoutParticipant>();
        for (int i = 0; i < 4; ++i)
            bodies.add(new ArrivalLayoutParticipant(
                    new Vec3(i, i * i, 0), new Vec3(8, 0, 0), new Vec3(0, 0, 0), .3F, new Vec3(0, 0, 1), 3, .25F));
        for (int self = 0; self < bodies.size(); ++self) {
            for (int option = 1; option < 4; ++option) {
                var result =
                        sdk.proposeArrivalRegion(ArrivalLayoutAlgorithm.TANGENT_GRID, bodies, self, option, 4, .05F);
                check(
                        result.status() == ArrivalLayoutStatus.SUCCESS
                                && result.subset().isPresent(),
                        "complete native proposal family");
                var region = result.subset().orElseThrow();
                var goal = bodies.get(self).goal();
                double x = region.position().x() - goal.x(),
                        y = region.position().y() - goal.y(),
                        z = region.position().z() - goal.z();
                check(
                        Math.sqrt(x * x + y * y + z * z) + region.tolerance() <= 3,
                        "native subset stays inside the original user region");
                check(region.tolerance() == .25F, "waypoint precision comes from the request");
            }
        }
        check(
                sdk.proposeArrivalRegion(ArrivalLayoutAlgorithm.TANGENT_GRID, bodies, 4, 1, 4, .05F)
                                .status()
                        == ArrivalLayoutStatus.INVALID_INPUT,
                "invalid participant index");
        check(
                sdk.proposeArrivalRegion(ArrivalLayoutAlgorithm.TANGENT_GRID, bodies, 0, 0, 4, .05F)
                                .status()
                        == ArrivalLayoutStatus.INVALID_INPUT,
                "original slot is not a layout proposal");
        check(
                sdk.proposeArrivalRegion(ArrivalLayoutAlgorithm.TANGENT_GRID, bodies, 0, 1, 4, Float.NaN)
                                .status()
                        == ArrivalLayoutStatus.INVALID_INPUT,
                "invalid margin");
        var narrow = new ArrivalLayoutParticipant(
                new Vec3(0, 0, 0), new Vec3(8, 0, 0), new Vec3(0, 0, 0), .3F, new Vec3(0, 0, 1), .1F, .25F);
        var refused = sdk.proposeArrivalRegion(ArrivalLayoutAlgorithm.TANGENT_GRID, List.of(narrow), 0, 1, 4, .05F);
        check(
                refused.status() == ArrivalLayoutStatus.UNAVAILABLE
                        && refused.subset().isEmpty(),
                "no implicit enlargement of the requested region");
        check(
                sdk.proposeArrivalRegion(ArrivalLayoutAlgorithm.TANGENT_GRID, List.of(), 0, 1, 4, .05F)
                                .status()
                        == ArrivalLayoutStatus.INVALID_INPUT,
                "empty group");
        placement(sdk, bodies);
        System.out.println("Java arrival layout contracts passed");
    }

    private static void placement(RGN sdk, List<ArrivalLayoutParticipant> bodies) {
        for (var algorithm : ArrivalPlacementAlgorithm.values()) {
            var result = sdk.prepareArrivalPlacement(algorithm, bodies, 1, 4, .05F, 65536, ExecutionControl.defaults());
            check(
                    result.status() == PathResultStatus.SUCCESS
                            && result.subsets().size() == bodies.size(),
                    "native cohort placement");
            check(result.peakBytes() > 0 && result.peakBytes() <= 65536, "admitted O(n) scratch is reported");
            for (int i = 0; i < bodies.size(); ++i) {
                var subset = result.subsets().get(i);
                check(subset.tolerance() == bodies.get(i).waypointTolerance(), "recipient precision is preserved");
                if (algorithm == ArrivalPlacementAlgorithm.TANGENT_GRID)
                    check(
                            sdk.proposeArrivalRegion(ArrivalLayoutAlgorithm.TANGENT_GRID, bodies, i, 1, 4, .05F)
                                    .subset()
                                    .orElseThrow()
                                    .equals(subset),
                            "batch grid preserves individual proposals");
            }
            var reversed = sdk.prepareArrivalPlacement(
                    algorithm, bodies.reversed(), 1, 4, .05F, 65536, ExecutionControl.defaults());
            check(reversed.status() == PathResultStatus.SUCCESS, "reversed native cohort");
            for (int i = 0; i < bodies.size(); ++i)
                check(
                        reversed.subsets().get(i).equals(result.subsets().get(bodies.size() - 1 - i)),
                        "transport preserves input-order publication after native assignment");
            var tiny = sdk.prepareArrivalPlacement(algorithm, bodies, 1, 4, .05F, 1, ExecutionControl.defaults());
            check(
                    tiny.status() == PathResultStatus.BUDGET_EXCEEDED
                            && tiny.subsets().isEmpty(),
                    "explicit admission refusal");
            try (var cancellation = sdk.cancellationToken();
                    var memory = sdk.retainedMemoryBudget(1)) {
                cancellation.cancel();
                var refused = sdk.prepareArrivalPlacement(
                        algorithm,
                        bodies,
                        1,
                        4,
                        .05F,
                        65536,
                        ExecutionControl.defaults().cancellation(cancellation));
                check(
                        refused.status() == PathResultStatus.CANCELLED
                                && refused.subsets().isEmpty(),
                        "native cancellation");
                var limited = sdk.prepareArrivalPlacement(
                        algorithm,
                        bodies,
                        1,
                        4,
                        .05F,
                        65536,
                        ExecutionControl.defaults().memory(memory));
                check(
                        limited.status() == PathResultStatus.BUDGET_EXCEEDED
                                && limited.subsets().isEmpty()
                                && memory.info().usedBytes() == 0,
                        "shared native admission rolls back");
            }
        }
        var grid = sdk.prepareArrivalPlacement(
                ArrivalPlacementAlgorithm.TANGENT_GRID, bodies, 1, 4, .05F, 65536, ExecutionControl.defaults());
        var perimeter = sdk.prepareArrivalPlacement(
                ArrivalPlacementAlgorithm.MINIMUM_COST_PERIMETER,
                bodies,
                1,
                4,
                .05F,
                65536,
                ExecutionControl.defaults());
        check(
                !new HashSet<>(grid.subsets()).equals(new HashSet<>(perimeter.subsets())),
                "explicit mode selection reaches distinct native geometry");
    }
}
