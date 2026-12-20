// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.movement.catalogue.BoundCatalogue;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.CubicMovement;
import rgn.movement.MovementDescription;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.ground.GroundHost.Sample;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.mission.RobotRegional;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalStreaming.Key;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.support.Revision;
import rgn.support.Status;

/** Synchronous borrowing only; the same native grant and scope implement every query. */
public final class NativeRegionCallbacks extends NativeCallback {
    private static final Rotation IDENTITY = new Rotation.Cardinal(
        Rotation.Axis.POSITIVE_X, Rotation.Axis.POSITIVE_Y, Rotation.Axis.POSITIVE_Z);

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
    private record GeometryLoad(Availability status, RegionalGeometry.Region region, long work,
                                NativeRegionalStreaming stream, Key key) {}
    private static GeometryLoad loadGeometry(RegionalGeometry.Provider provider,
                                              Revision requested, long transferBytes,
                                              long availableWork) {
        var loaded = provider.load(requested, transferBytes, availableWork);
        if (loaded.status() == Status.READY && provider instanceof NativeRegionalStreaming.Resident cached)
            return new GeometryLoad(availability(loaded.status()), loaded.region(), loaded.work(),
                                    cached.stream(), cached.key(requested));
        return new GeometryLoad(availability(loaded.status()), loaded.region(), loaded.work(),
                                null, null);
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
    record Source(RegionalRefinement.SourceProvider provider, Optional<Domain> domain,
                  boolean profiled) {}

    public record RouteInput(PublicRegionalTopology topology, RegionalRefinement.Provider declared,
                             RegionalGeometry.Provider geometry, Source source) {}

    public static RouteInput bindRoute(RobotRegional.Route route) {
        var topology = new PublicRegionalTopology(route);
        return switch (route.detail()) {
            case RobotRegional.Declared value -> new RouteInput(topology, value.provider(), null, null);
            case RobotRegional.Geometry value -> new RouteInput(topology, null, value.provider(), null);
            case RobotRegional.Source value -> new RouteInput(topology, null, null, bindSource(value.provider()));
        };
    }

    static Source bindSource(RegionalRefinement.SourceProvider provider) {
        Objects.requireNonNull(provider);
        if (provider instanceof RegionalRefinement.SourceProvider.InDomain fixed)
            return new Source(fixed.provider(), Optional.of(fixed.domain()),
                              fixed.provider() instanceof
                                  RegionalRefinement.ProfiledSourceProvider);
        return new Source(provider, Optional.empty(),
                          provider instanceof RegionalRefinement.ProfiledSourceProvider);
    }

    private static RegionalRefinement.SourceLoad load(Source provider, Revision requested,
                                                      long token) {
        try (var context = NativeQueryContext.open(token)) {
            return provider.provider().load(requested, context);
        }
    }
    private static NativeRegionalWorld.Load prepareLoad(RegionalRefinement.SourceLoad value) {
        Objects.requireNonNull(value);
        return new NativeRegionalWorld.Load(
            availability(value.status()), value.region().map(region -> {
                if (!(region.models() instanceof BoundCatalogue models))
                    throw new IllegalArgumentException(
                        "Regional catalogue is not owned by the RGN native backend");
                var rotation = region.rotation();
                return new NativeRegionalWorld.Region(
                    region.source(), models.borrowForCapture(), region.bounds(),
                    region.translation(),
                    rotation.map(PlacementRotation::rotation).orElse(IDENTITY),
                    rotation.map(PlacementRotation::maximumPositionError),
                    rotation.map(PlacementRotation::maximumVelocityError),
                    region.maximumScratchBytes(), region.callbacks().maximumCallbackBytes(),
                    region.domain());
            }));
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
