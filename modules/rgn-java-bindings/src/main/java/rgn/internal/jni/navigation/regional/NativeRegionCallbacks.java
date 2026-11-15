// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.CubicMovement;
import rgn.movement.MovementDescription;
import rgn.navigation.ground.GroundHost.Sample;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.Revision;
import rgn.support.Status;

/** Synchronous borrowing only; the same native grant and scope implement every query. */
public final class NativeRegionCallbacks extends NativeCallback {
    private NativeRegionCallbacks() {}
    private record DeclaredLoad(Availability status, RegionalRefinement.Region region, long work) {}
    private static DeclaredLoad loadDeclared(RegionalRefinement.Provider provider,
                                             Revision requested, long transferBytes,
                                             long availableWork) {
        var loaded = provider.load(requested, transferBytes, availableWork);
        return new DeclaredLoad(availability(loaded.status()), loaded.region(), loaded.work());
    }
    private static MovementDescription declaredDescription(CubicMovement movement) {
        return MovementValues.description(movement, OptionalDouble.empty(), false, Optional.empty());
    }
    private record GeometryLoad(Availability status, RegionalGeometry.Region region, long work) {}
    private static GeometryLoad loadGeometry(RegionalGeometry.Provider provider,
                                              Revision requested, long transferBytes,
                                              long availableWork) {
        var loaded = provider.load(requested, transferBytes, availableWork);
        return new GeometryLoad(availability(loaded.status()), loaded.region(), loaded.work());
    }
    private static Sample sampleGround(Sampler sampler, int polygon, Vec3 point, long work) {
        return sampler.sample(polygon, point, work);
    }
    static Availability availability(Status status) {
        return switch (status) {
            case READY -> Availability.READY;
            case MISSING_DATA -> Availability.MISSING_DATA;
            case UNSUPPORTED -> Availability.UNSUPPORTED;
            case INVALID -> Availability.INVALID;
            case WORK_LIMIT -> Availability.WORK_LIMIT;
            case MEMORY_LIMIT -> Availability.MEMORY_LIMIT;
            case STALE -> Availability.STALE;
            case ALLOCATION_FAILURE -> Availability.ALLOCATION_FAILURE;
            case NUMERIC_RANGE -> Availability.NUMERIC_RANGE;
            default -> Availability.CALLBACK_FAILURE;
        };
    }
    private static NativeRegionalWorld.Load load(NativeRegionalWorld.Provider provider,
                                                 Revision requested, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(provider.load(requested, context));
        }
    }
    private static RegionalRouteAnchor anchor(NativeRegionalWorld.Topology topology, long state,
                                              long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(topology.anchor(state, context));
        }
    }
    private static RegionalRouteLink link(NativeRegionalWorld.Topology topology, long from,
                                          long target, long action, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(topology.link(from, target, action, context));
        }
    }
    private static RegionalRouteAnchor publicAnchor(PublicRegionalTopology topology, long state,
                                                    long token) {
        try (var context = NativeQueryContext.open(token)) {
            return topology.anchor(state, context);
        }
    }
    private static PublicRegionalTopology.DeclaredLink
    publicLink(PublicRegionalTopology topology, long from, long target, long action, long token) {
        try (var context = NativeQueryContext.open(token)) {
            return topology.link(from, target, action, context);
        }
    }
}
