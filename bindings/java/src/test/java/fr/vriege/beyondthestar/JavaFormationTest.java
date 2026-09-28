package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.NavigationTransform;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.coordination.FormationAgent;
import fr.vriege.beyondthestar.navigation.coordination.FormationResult;
import fr.vriege.beyondthestar.navigation.coordination.FormationShape;
import fr.vriege.beyondthestar.navigation.coordination.FormationSlot;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.util.List;

final class JavaFormationTest {
    private JavaFormationTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var frame = NavigationTransform.at(new Vec3(10, 20, 30))
                .forward(new Vec3(0, 0, 1))
                .up(new Vec3(0, 1, 0));
        FormationResult column;
        try (var job = sdk.formation(s -> s.maximumAgents(4)
                .maximumSlots(4)
                .maximumEvaluations(4096)
                .shape(FormationShape.WEDGE)
                .columns(3)
                .spacing(1.5F)
                .corridorWidth(1)
                .clearanceMargin(.1F)
                .switchPenalty(2))) {
            job.frame(frame);
            for (int i = 0; i < 4; ++i) {
                long id = i + 1;
                job.add(FormationAgent.configure(a ->
                        a.id(id).position(Vec3.ZERO).radius(.3F).maximumSpeed(2).previousSlot(0)));
            }
            var info = job.execute(1);
            check(
                    info.status() == PathResultStatus.SUCCESS
                            && info.narrowed()
                            && info.shape() == FormationShape.COLUMN
                            && info.columns() == 1,
                    "narrowed formation");
            column = job.result();
            check(column.assignments().size() == 4 && column.info().equals(job.info()), "copied diagnostics");
            for (var assignment : column.assignments()) {
                check(
                        assignment.position().x() == 10 && assignment.position().y() == 20,
                        "shared rigid frame and passage width");
            }
        }
        try (var job = sdk.formation(s -> s.shape(FormationShape.WEDGE).switchPenalty(1000))) {
            job.frame(frame);
            for (var assignment : column.assignments())
                job.add(FormationAgent.configure(a -> a.id(assignment.agent())
                        .position(assignment.position())
                        .radius(.3F)
                        .maximumSpeed(2)
                        .previousSlot(assignment.slot())));
            check(job.execute(1).status() == PathResultStatus.SUCCESS, "reassembly");
            var result = job.result();
            check(
                    !result.info().narrowed() && result.info().shape() == FormationShape.WEDGE,
                    "original shape restored");
            for (int i = 0; i < 4; ++i)
                check(
                        result.assignments().get(i).slot()
                                == column.assignments().get(i).slot(),
                        "slot ownership hysteresis");
        }
        try (var job = sdk.formation(s -> s.shape(FormationShape.CUSTOM))) {
            job.add(FormationAgent.configure(a -> a.id(1).maximumSpeed(1).radius(.1F)))
                    .add(FormationAgent.configure(a -> a.id(2).maximumSpeed(1).radius(.1F)));
            job.slots(List.of(
                    FormationSlot.configure(
                            s -> s.id(11).position(new Vec3(-2, 0, 0)).clearance(.2F)),
                    FormationSlot.configure(
                            s -> s.id(22).position(new Vec3(2, 0, 0)).clearance(.2F))));
            var costs = new double[] {Double.POSITIVE_INFINITY, 1, 1, Double.POSITIVE_INFINITY};
            job.costs(costs);
            costs[1] = Double.POSITIVE_INFINITY;
            check(job.execute(1).status() == PathResultStatus.SUCCESS, "owned custom route costs");
            var result = job.result();
            check(
                    result.info().totalCost() == 2
                            && result.assignments().getFirst().slot() == 22
                            && result.assignments().getLast().slot() == 11,
                    "forbidden matching edges");
        }
        try (var job = sdk.formation(s -> s.maximumEvaluations(1))) {
            job.add(FormationAgent.configure(a -> a.id(1).maximumSpeed(1)));
            check(
                    job.execute(1).status() == PathResultStatus.BUDGET_EXCEEDED
                            && job.result().assignments().isEmpty(),
                    "no partial placement under quota");
        }
        try (var job = sdk.formation(s -> s.shape(FormationShape.CUSTOM).maximumAssignments(4))) {
            job.add(FormationAgent.configure(a -> a.id(1).maximumSpeed(1).radius(.1F)));
            job.slots(List.of(
                    FormationSlot.configure(
                            s -> s.id(11).position(new Vec3(2, 0, 0)).clearance(.2F)),
                    FormationSlot.configure(
                            s -> s.id(22).position(new Vec3(4, 0, 0)).clearance(.2F))));
            check(
                    job.execute(0).status() == PathResultStatus.SUCCESS
                            && job.result().assignments().getFirst().slot() == 11,
                    "first native matching");
            check(
                    job.next().status() == PathResultStatus.SUCCESS
                            && job.result().assignments().getFirst().slot() == 22,
                    "next native matching");
            check(job.next().status() == PathResultStatus.NO_PATH, "native matching exhaustion");
        }
        try (var job = sdk.formation(s -> s.shape(FormationShape.CIRCLE))) {
            job.add(FormationAgent.configure(a -> a.id(1).maximumSpeed(1)));
            job.cancel();
            check(job.execute(1).status() == PathResultStatus.CANCELLED, "cancelled placement");
        }
        System.out.println("Java formation contracts passed");
    }

    private static void check(boolean ok, String why) {
        if (!ok) throw new AssertionError(why);
    }
}
