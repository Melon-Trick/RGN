package fr.vriege.rgn.internal.coordination.catalog;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.coordination.cbs.NativeCbsQuery;
import fr.vriege.rgn.internal.coordination.playback.NativePlaybackSchedule;
import fr.vriege.rgn.internal.coordination.reservation.NativePreparedReservations;
import fr.vriege.rgn.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.navigation.coordination.PreparedReservationCatalog;
import fr.vriege.rgn.navigation.coordination.ReservationCatalogPreparation;
import fr.vriege.rgn.navigation.coordination.ReservationCatalogResult;
import fr.vriege.rgn.navigation.coordination.ReservationCbsMetrics;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.coordination.ReservationRouteCatalogConfig;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.engine.actions.ActionPredictor;
import fr.vriege.rgn.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Native catalog transport. Route generation, selection and publication remain in C++. */
public final class NativeReservationCatalog {
    private NativeReservationCatalog() {}

    public static ReservationCatalogResult prepared(
            NativeFunctions functions,
            Reservations owner,
            List<PreparedReservationCatalog> input,
            ReservationRecoveryConfig config,
            boolean preview) {
        var catalogs = List.copyOf(input);
        if (catalogs.isEmpty() || catalogs.size() > config.maximumAgents())
            throw new IllegalArgumentException("invalid catalog group size");
        long points = 0;
        for (var catalog : catalogs) {
            if (catalog.routes().isEmpty()) throw new IllegalArgumentException("empty route catalog");
            for (var route : catalog.routes()) {
                points = Math.addExact(points, route.schedule().points().size());
                if (points > config.maximumPoints()) throw new IllegalArgumentException("catalog point quota exceeded");
            }
        }
        return NativeResource.borrowAll(functions, List.of(owner), handles -> {
            try (var arena = Arena.ofConfined()) {
                int count = catalogs.size();
                var agents =
                        arena.allocate(Math.multiplyExact((long) count, NativeAbi.PreparedReservationCatalog.SIZE), 8);
                for (int i = 0; i < count; ++i) {
                    long at = (long) i * NativeAbi.PreparedReservationCatalog.SIZE;
                    agents.set(
                            ADDRESS,
                            at + NativeAbi.PreparedReservationCatalog.ROUTES,
                            NativePreparedReservations.writeCatalogRoutes(
                                    arena, owner, catalogs.get(i).routes(), config));
                    agents.set(
                            JAVA_LONG,
                            at + NativeAbi.PreparedReservationCatalog.ROUTE_COUNT,
                            catalogs.get(i).routes().size());
                    var target = catalogs.get(i).destination();
                    if (target != null) {
                        var destination = arena.allocate(NativeAbi.ReservationCatalogDestination.SIZE, 4);
                        NativeGeometry.writeVec3(destination, NativeAbi.ReservationCatalogDestination.POSITION, target);
                        destination.set(
                                JAVA_FLOAT,
                                NativeAbi.ReservationCatalogDestination.TOLERANCE,
                                catalogs.get(i).arrivalTolerance());
                        agents.set(ADDRESS, at + NativeAbi.PreparedReservationCatalog.DESTINATION, destination);
                    }
                }
                var recovery = NativeReservationRecovery.allocate(arena, count, config);
                var output = allocate(arena, recovery, count);
                return NativeCbsQuery.borrow(
                        functions,
                        config.cbsSettings(),
                        () -> {
                            functions
                                    .reservation()
                                    .reservationsCatalog(
                                            preview,
                                            handles.getFirst(),
                                            agents,
                                            count,
                                            recovery.settings(),
                                            output.descriptor());
                            return read(recovery, output, count);
                        },
                        recovery.cbsSettings());
            }
        });
    }

    public static ReservationCatalogResult engine(
            NativeFunctions functions,
            MemorySegment engine,
            MemorySegment table,
            MemorySegment observations,
            List<ActionPredictor> predictors,
            MemorySegment destinations,
            ReservationRouteCatalogConfig routes,
            ReservationRecoveryConfig config) {
        return NativePlaybackSchedule.withPredictors(functions, predictors, (arena, callbacks, contexts) -> {
            int count = predictors.size();
            var settings = NativeStructures.structure(arena, NativeAbi.ReservationRouteCatalogSettings.SIZE);
            settings.set(
                    JAVA_INT,
                    NativeAbi.ReservationRouteCatalogSettings.ALGORITHM,
                    routes.algorithm().ordinal());
            settings.set(
                    JAVA_FLOAT, NativeAbi.ReservationRouteCatalogSettings.EXCLUSION_RADIUS, routes.exclusionRadius());
            settings.set(JAVA_LONG, NativeAbi.ReservationRouteCatalogSettings.MAXIMUM_ROUTES, routes.maximumRoutes());
            settings.set(JAVA_LONG, NativeAbi.ReservationRouteCatalogSettings.MAXIMUM_BYTES, routes.maximumBytes());
            var recovery = NativeReservationRecovery.allocate(arena, count, config);
            var output = allocate(arena, recovery, count);
            return NativeCbsQuery.borrow(
                    functions,
                    config.cbsSettings(),
                    () -> {
                        functions
                                .engineCoordination()
                                .engineReservationCatalog(
                                        engine,
                                        table,
                                        observations,
                                        count,
                                        destinations,
                                        settings,
                                        recovery.settings(),
                                        output.descriptor(),
                                        callbacks,
                                        contexts);
                        return read(recovery, output, count);
                    },
                    recovery.cbsSettings());
        });
    }

    private record Output(MemorySegment descriptor, MemorySegment indices) {}

    private static Output allocate(Arena arena, NativeReservationRecovery.Buffers recovery, int count) {
        var output = NativeStructures.structure(arena, NativeAbi.ReservationCatalogBuffer.SIZE);
        output.set(
                ADDRESS,
                NativeAbi.ReservationCatalogBuffer.RECOVERY,
                NativeReservationRecovery.descriptor(arena, recovery, count));
        var indices = arena.allocate(JAVA_LONG, count);
        output.set(ADDRESS, NativeAbi.ReservationCatalogBuffer.SELECTED_ROUTES, indices);
        output.set(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.SELECTED_CAPACITY, count);
        return new Output(output, indices);
    }

    private static ReservationCatalogResult read(
            NativeReservationRecovery.Buffers recovery, Output buffers, int count) {
        var output = buffers.descriptor();
        int selected = Math.toIntExact(output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.SELECTED_COUNT));
        if (selected < 0 || selected > count) throw new IllegalStateException("invalid native catalog selection count");
        var indices = new ArrayList<Long>(selected);
        for (int i = 0; i < selected; ++i) indices.add(buffers.indices().getAtIndex(JAVA_LONG, i));
        var metrics = new ReservationCbsMetrics(
                output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.HIGH_LEVEL_ADMISSIONS),
                output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.EXPANSIONS),
                output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.CONFLICT_WITNESSES),
                output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.PEAK_ADMITTED_BYTES),
                output.get(JAVA_DOUBLE, NativeAbi.ReservationCatalogBuffer.TOTAL_ARRIVAL_SECONDS));
        return new ReservationCatalogResult(
                NativeReservationRecovery.read(recovery, count),
                indices,
                metrics,
                output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.FINE_QUERIES),
                output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.PREPARED_ROUTES),
                output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.PEAK_RETAINED_PREPARATION_BYTES),
                new ReservationCatalogPreparation(
                        output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.PREPARED_AGENTS),
                        output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.SUPPLIED_POINTS),
                        output.get(JAVA_LONG, NativeAbi.ReservationCatalogBuffer.POINT_LIMITED) != 0));
    }
}
