package fr.vriege.rgn;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.rgn.internal.coordination.cbs.NativeCbsQuery;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.navigation.coordination.PreparedReservationCatalog;
import fr.vriege.rgn.navigation.coordination.ReservationCbsBudgetMode;
import fr.vriege.rgn.navigation.coordination.ReservationCbsConfig;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.util.List;

final class JavaCbsBudgetContract {
    private JavaCbsBudgetContract() {}

    private static void require(boolean value, String why) {
        if (!value) throw new AssertionError(why);
    }

    static void transport() {
        var config = ReservationCbsConfig.configure(s -> s.budget(ReservationCbsBudgetMode.TIME_AND_MEMORY)
                .nodes(0)
                .expansions(0)
                .seconds(2.5));
        try (var arena = Arena.ofConfined()) {
            var nativeSettings = NativeCbsQuery.write(arena, config);
            require(
                    nativeSettings.get(JAVA_INT, NativeAbi.ReservationCbsSettings.BUDGET_MODE) == 1
                            && nativeSettings.get(JAVA_DOUBLE, NativeAbi.ReservationCbsSettings.MAXIMUM_SECONDS) == 2.5,
                    "automatic mode and duration reach the actual ABI tail");
        }
        for (double invalid : new double[] {0., -1., Double.NaN, Double.POSITIVE_INFINITY}) {
            boolean refused = false;
            try {
                ReservationCbsConfig.configure(
                        s -> s.budget(ReservationCbsBudgetMode.TIME_AND_MEMORY).seconds(invalid));
            } catch (IllegalArgumentException expected) {
                refused = true;
            }
            require(refused, "automatic requires finite positive seconds");
        }
        var defaults = ReservationCbsConfig.defaults();
        require(
                new ReservationCbsConfig(
                                        defaults.maximumNodes(),
                                        defaults.maximumExpansions(),
                                        defaults.maximumBytes(),
                                        null)
                                .budgetMode()
                        == ReservationCbsBudgetMode.FIXED,
                "historical constructor keeps fixed budgets");
    }

    private static ReservationRecoveryConfig dynamic(ReservationRecoveryConfig source, long bytes, double seconds) {
        var cbs = source.cbsSettings();
        return new ReservationRecoveryConfig(
                source.timeStep(),
                source.trackingMargin(),
                source.maximumSteps(),
                source.goalHoldSeconds(),
                source.maximumAgents(),
                source.maximumPoints(),
                source.braking(),
                source.delayDeparture(),
                source.maximumPriorityOrders(),
                source.algorithm(),
                new ReservationCbsConfig(
                        0,
                        0,
                        bytes,
                        cbs.memoryBudget(),
                        cbs.execution(),
                        cbs.searchAlgorithm(),
                        cbs.maximumObjectiveFactor(),
                        ReservationCbsBudgetMode.TIME_AND_MEMORY,
                        seconds));
    }

    static void behavior(
            Reservations table, List<PreparedReservationCatalog> catalogs, ReservationRecoveryConfig source) {
        var before = table.info();
        var reference = table.previewCatalog(catalogs, source);
        var automatic = table.previewCatalog(
                catalogs, dynamic(source, source.cbsSettings().maximumBytes(), 5));
        require(
                automatic.recovery().status() == PathResultStatus.SUCCESS
                        && automatic.selectedRoutes().equals(reference.selectedRoutes())
                        && automatic.metrics().totalArrivalSeconds()
                                == reference.metrics().totalArrivalSeconds()
                        && table.info().equals(before),
                "automatic FFM preserves exact result and pure preview");
        require(
                table.previewCatalog(catalogs, dynamic(source, 1, 5)).recovery().status()
                        == PathResultStatus.BUDGET_EXCEEDED,
                "automatic FFM retains hard admitted-memory cap");
        require(
                table.previewCatalog(
                                        catalogs,
                                        dynamic(source, source.cbsSettings().maximumBytes(), 1e-200))
                                .recovery()
                                .status()
                        == PathResultStatus.TIMED_OUT,
                "automatic FFM enforces duration without fallback");
    }
}
