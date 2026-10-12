package fr.vriege.rgn;

import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.rgn.internal.coordination.cbs.NativeCbsQuery;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.navigation.coordination.PreparedReservationCatalog;
import fr.vriege.rgn.navigation.coordination.ReservationCbsConfig;
import fr.vriege.rgn.navigation.coordination.ReservationCbsSearchAlgorithm;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.query.PathResultStatus;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.lang.foreign.Arena;
import java.util.List;

final class JavaBoundedCbsContract {
    private JavaBoundedCbsContract() {}

    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void verifyTransport() {
        JavaCbsBudgetContract.transport();
        var defaults = ReservationCbsConfig.defaults();
        var config = new ReservationCbsConfig(
                defaults.maximumNodes(),
                defaults.maximumExpansions(),
                defaults.maximumBytes(),
                null,
                new ExecutionControl(null, null, 2.5),
                ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL,
                1.25);
        try (var arena = Arena.ofConfined()) {
            var first = NativeCbsQuery.write(arena, config);
            var second = NativeCbsQuery.write(arena, config);
            var marker = new Object();
            var result = NativeCbsQuery.borrow(
                    null,
                    config,
                    () -> {
                        var control = first.get(ADDRESS, NativeAbi.ReservationCbsSettings.EXECUTION);
                        require(
                                control.address() != 0
                                        && control.address()
                                                == second.get(ADDRESS, NativeAbi.ReservationCbsSettings.EXECUTION)
                                                        .address(),
                                "independent CBS consumers borrow the same execution ledger");
                        return marker;
                    },
                    first,
                    second);
            require(result == marker, "CBS operation returns its own result without a recovery buffer");
            var failure = new IllegalStateException("operation rejected");
            try {
                NativeCbsQuery.borrow(
                        null,
                        config,
                        () -> {
                            throw failure;
                        },
                        first,
                        second);
                throw new AssertionError("CBS operation failure must escape");
            } catch (IllegalStateException caught) {
                require(caught == failure, "CBS borrowing preserves the operation failure");
            }
            require(
                    NativeCbsQuery.borrow(null, config, () -> marker, first) == marker,
                    "a new synchronous CBS operation remains possible after failure");
        }
    }

    private static ReservationRecoveryConfig configured(
            ReservationRecoveryConfig source, double factor, ReservationCbsSearchAlgorithm algorithm) {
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
                        cbs.maximumNodes(),
                        cbs.maximumExpansions(),
                        cbs.maximumBytes(),
                        cbs.memoryBudget(),
                        cbs.execution(),
                        algorithm,
                        factor));
    }

    static void verify(Reservations table, List<PreparedReservationCatalog> catalogs, ReservationRecoveryConfig exact) {
        JavaCbsBudgetContract.behavior(table, catalogs, exact);
        for (int retired : new int[] {2, -1, Integer.MAX_VALUE}) {
            boolean rejected = false;
            try {
                ReservationCbsSearchAlgorithm.fromNative(retired);
            } catch (IllegalArgumentException expected) {
                rejected = true;
            }
            require(rejected, "unsupported CBS identity rejected");
        }
        var before = table.info();
        var reference = table.previewCatalog(catalogs, exact);
        require(reference.recovery().status() == PathResultStatus.SUCCESS, "bounded CBS requires a feasible oracle");
        double optimum = reference.metrics().totalArrivalSeconds();
        for (var algorithm : new ReservationCbsSearchAlgorithm[] {ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL}) {
            for (double factor : new double[] {1., Math.nextUp(1.), 1.01, 1.25, 2.}) {
                var config = configured(exact, factor, algorithm);
                var result = table.previewCatalog(catalogs, config);
                require(
                        result.recovery().status() == PathResultStatus.SUCCESS
                                && result.metrics().totalArrivalSeconds() >= optimum
                                && result.metrics().totalArrivalSeconds() <= factor * optimum
                                && before.equals(table.info()),
                        "bounded native catalog guarantee and pure preview");
                if (factor == 1. && algorithm == ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL)
                    require(
                            result.selectedRoutes().equals(reference.selectedRoutes())
                                    && result.recovery()
                                            .schedules()
                                            .equals(reference.recovery().schedules())
                                    && result.metrics().expansions()
                                            == reference.metrics().expansions(),
                            "factor one native exact parity");
            }
        }
        for (var algorithm : new ReservationCbsSearchAlgorithm[] {ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL}) {
            var config = configured(exact, 1.25, algorithm);
            var preview = table.previewCatalog(catalogs, config);
            var published = table.publishCatalog(catalogs, config);
            require(
                    published.recovery().status() == PathResultStatus.SUCCESS
                            && published.selectedRoutes().equals(preview.selectedRoutes())
                            && published
                                    .recovery()
                                    .schedules()
                                    .equals(preview.recovery().schedules()),
                    "bounded native atomic publication matches preview");
        }
        var cbs = exact.cbsSettings();
        require(
                new ReservationCbsConfig(cbs.maximumNodes(), cbs.maximumExpansions(), cbs.maximumBytes(), null)
                                        .searchAlgorithm()
                                == ReservationCbsSearchAlgorithm.EXACT
                        && new ReservationCbsConfig(
                                                cbs.maximumNodes(),
                                                cbs.maximumExpansions(),
                                                cbs.maximumBytes(),
                                                null,
                                                cbs.execution())
                                        .maximumObjectiveFactor()
                                == 1.,
                "old constructors preserve exact defaults");
        for (double factor : new double[] {0., Math.nextDown(1.), Double.NaN, Double.POSITIVE_INFINITY}) {
            boolean rejected = false;
            try {
                configured(exact, factor, ReservationCbsSearchAlgorithm.BOUNDED_ARRIVAL);
            } catch (IllegalArgumentException expected) {
                rejected = true;
            }
            require(rejected, "invalid bounded factor rejected before native transport");
        }
    }
}
