package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.coordination.arrival.ArrivalSubset;
import fr.vriege.rgn.navigation.coordination.arrival.RestedArrivalParticipant;
import fr.vriege.rgn.navigation.coordination.arrival.RestedArrivalStatus;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Shared native proposal, original-region, authority and admission contracts through FFM. */
final class JavaRestedArrivalTest {
    private JavaRestedArrivalTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = RGN.loadDefault();
        var zero = new Vec3(0, 0, 0);
        for (float scale : new float[] {.125F, 1, 16})
            for (boolean reverse : new boolean[] {false, true}) {
                var region = new ArrivalSubset(new Vec3(512, -256, 128), 4 * scale);
                var values = new ArrayList<RestedArrivalParticipant>();
                for (int i = 0; i < 3; ++i)
                    values.add(new RestedArrivalParticipant(
                            new Vec3(512 + i * scale, -256, 128), zero, zero, region, .25F * scale, i != 2, i != 2));
                if (reverse) Collections.reverse(values);
                var result = sdk.proposeRestedArrivals(values, 3, 65536, ExecutionControl.defaults());
                check(
                        result.status() == RestedArrivalStatus.SUCCESS
                                && result.subsets().size() == 2
                                && result.peakBytes() > 0,
                        "admitted native cohort");
                for (int i = 0; i < values.size(); ++i) {
                    var value = values.get(i);
                    check(result.subsets().containsKey(i) == value.pending(), "only pending indices proposed");
                    if (value.pending())
                        check(
                                result.subsets()
                                        .get(i)
                                        .equals(new ArrivalSubset(value.position(), value.executionTolerance())),
                                "position and precision unchanged");
                }
                check(
                        sdk.proposeRestedArrivals(values, 2, 65536, ExecutionControl.defaults())
                                        .status()
                                == RestedArrivalStatus.BUDGET_EXCEEDED,
                        "participant quota");
                check(
                        sdk.proposeRestedArrivals(values, 3, 1, ExecutionControl.defaults())
                                        .status()
                                == RestedArrivalStatus.BUDGET_EXCEEDED,
                        "scratch quota");
                try (var cancellation = sdk.cancellationToken();
                        var memory = sdk.retainedMemoryBudget(1)) {
                    cancellation.cancel();
                    check(
                            sdk.proposeRestedArrivals(
                                                    values,
                                                    3,
                                                    65536,
                                                    ExecutionControl.defaults().cancellation(cancellation))
                                            .status()
                                    == RestedArrivalStatus.CANCELLED,
                            "cooperative cancellation");
                    check(
                            sdk.proposeRestedArrivals(
                                                            values,
                                                            3,
                                                            65536,
                                                            ExecutionControl.defaults()
                                                                    .memory(memory))
                                                    .status()
                                            == RestedArrivalStatus.BUDGET_EXCEEDED
                                    && memory.info().usedBytes() == 0,
                            "shared ledger released on refusal");
                }
            }
        for (int mode = 0; mode < 4; ++mode) {
            var value = new RestedArrivalParticipant(
                    new Vec3(mode == 2 ? 4 : 1, 0, 0),
                    mode == 1 ? new Vec3(.001F, 0, 0) : zero,
                    zero,
                    new ArrivalSubset(zero, 4),
                    mode == 3 ? 0 : .25F,
                    true,
                    mode != 0);
            var result = sdk.proposeRestedArrivals(List.of(value), 1, 65536, ExecutionControl.defaults());
            var statuses = new RestedArrivalStatus[] {
                RestedArrivalStatus.DENIED,
                RestedArrivalStatus.UNAVAILABLE,
                RestedArrivalStatus.UNAVAILABLE,
                RestedArrivalStatus.INVALID_INPUT
            };
            check(result.status() == statuses[mode] && result.subsets().isEmpty(), "explicit refusal without proposal");
        }
    }
}
