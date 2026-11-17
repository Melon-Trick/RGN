// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Bounds;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.navigation.context.NativeContext.SourceLimits;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.movement.MovementValues;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.navigation.search.SearchSpace;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementWorld;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.regional.RegionalRefinementInput;
import rgn.navigation.regional.RegionalWorld;
import rgn.movement.MovementDescription;
import rgn.movement.Observation;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Shared world identity and bounded regional PMR, never an execution authority.
 * Plans retain these roots; search/execution grants stay per plan. */
public final class NativeRegionalWorld extends NativeOwner implements RegionalWorld {
    private record
        Connector(Revision model, MovementDescription description, double duration, String key) {}
    private record Restart(NativePlan previous, Observation observation,
                           Optional<Connector> connector) {}

    public record Build(Status status, long handleBytes, Optional<NativeRegionalWorld> world) {}
    /** The route spends lookupWork. Preparation, when entered, reports its own grant. */
    public record RouteBuild(Status lookupStatus, long lookupWork, boolean finalStep,
                             long detailResidentBytes, long detailPeakBytes,
                             Optional<NativePlan.Build> preparation) {}
    public record Limits(NativePlan.Limits plan, long maximumLoadBytes, long maximumProviderBytes,
                         long maximumCallbackBytes) {
        public Limits {
            Objects.requireNonNull(plan);
            if (maximumLoadBytes < 0 || maximumProviderBytes < 0 || maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative regional limit");
        }
    }
    /** Sources own their models through the captured catalogue. Bounds use the common frame. */
    public record
        Region(MovementSource source, NativeCatalogue models, Bounds bounds, Vec3 translation,
               Rotation rotation, Optional<Double> maximumRoundTripError,
               Optional<Double> maximumVelocityRoundTripError, SourceLimits limits) {
        public Region {
            Objects.requireNonNull(source);
            Objects.requireNonNull(models);
            Objects.requireNonNull(bounds);
            Objects.requireNonNull(translation);
            Objects.requireNonNull(rotation);
            Objects.requireNonNull(maximumRoundTripError);
            Objects.requireNonNull(maximumVelocityRoundTripError);
            Objects.requireNonNull(limits);
        }
    }
    public record Load(Availability status, Optional<Region> region) {
        public Load {
            Objects.requireNonNull(status);
            Objects.requireNonNull(region);
        }
    }
    @FunctionalInterface
    public interface Provider {
        Load load(Revision region, QueryContext context);
    }
    /** The same revision covers the abstract graph, goal, body/profile, anchors and links. */
    public interface Topology extends SearchSpace {
        RegionalRouteAnchor anchor(long state, QueryContext context);
        RegionalRouteLink link(long from, long target, long action, QueryContext context);
    }
    private NativeRegionalWorld(long handle) { super(handle); }
    public static NativeRegionalWorld open(Revision revision, Vec3 gravity,
                                            MovementValidator validator) {
        return open(revision, gravity, validator, true);
    }
    static NativeRegionalWorld open(Revision revision, Vec3 gravity,
                                   MovementValidator validator, boolean exclusiveClose) {
        var input = new AgentPlanRequest.World(revision, gravity, validator);
        if (revision.identity() == 0 || revision.revision() == 0 || !gravity.finite())
            throw failure(Status.INVALID);
        var build = create(RequestWorld.create(input), controlBytes(), Long.MAX_VALUE,
                           exclusiveClose);
        return build.world().orElseThrow(() -> failure(build.status()));
    }
    static NativeRegionalWorld require(RegionalWorld world) {
        if (!(Objects.requireNonNull(world) instanceof NativeRegionalWorld nativeWorld))
            throw new IllegalArgumentException("Regional world is not owned by the RGN native backend");
        nativeWorld.checkOpen();
        return nativeWorld;
    }
    private static PlanningException failure(Status status) {
        return new PlanningException(new Report(status, 0, 0, 0, 0), null);
    }

    public static long controlBytes() { return controlBytesValue(); }
    public static long providerBytes() { return providerBytesValue(); }
    public static Build create(MovementWorld world, long maximumHandleBytes,
                               long maximumRegionalBytes) {
        return create(world, maximumHandleBytes, maximumRegionalBytes, false);
    }
    public static Build createWithExclusiveClose(MovementWorld world, long maximumHandleBytes,
                                                 long maximumRegionalBytes) {
        return create(world, maximumHandleBytes, maximumRegionalBytes, true);
    }
    private static Build create(MovementWorld world, long maximumHandleBytes,
                                long maximumRegionalBytes, boolean exclusiveClose) {
        Objects.requireNonNull(world);
        if (maximumHandleBytes < 0 || maximumRegionalBytes < 0)
            throw new IllegalArgumentException("Negative regional world limit");
        return createValue(world, maximumHandleBytes, maximumRegionalBytes, exclusiveClose);
    }
    /** Actual shared PMR payload, including regional plans/search; excludes fixed controls and VM/host data. */
    public long residentBytes() {
        long handle = enter();
        try {
            return residentBytesValue(handle);
        } finally {
            leave();
        }
    }
    /** Joined local state/action IDs must fit the kernel's 62-bit domain.
     * Out-of-range IDs are refused natively; the bridge never truncates/remaps them. */
    public NativePlan.Build open(NativeProfile profile, NativeRegistries search,
                                 RegionalRequest request, Provider provider, Limits limits) {
        Objects.requireNonNull(profile);
        Objects.requireNonNull(search);
        Objects.requireNonNull(request);
        Objects.requireNonNull(provider);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return openValue(handle, profile, search, request, provider, limits);
        } finally {
            leave();
        }
    }
    /** Resolve only the selected native guide step, without recopying its path.
     * Lookup/load/preparation use the plan's one cumulative grant. */
    public NativePlan.Build openRoute(NativeProfile profile, NativeRegistries search,
                                      NativeRegionalGuide guide, long index, long body,
                                      Revision window, Provider provider, Limits limits,
                                      long maximumLookupBytes) {
        Objects.requireNonNull(profile);
        Objects.requireNonNull(search);
        Objects.requireNonNull(guide);
        Objects.requireNonNull(window);
        Objects.requireNonNull(provider);
        Objects.requireNonNull(limits);
        if (index < 0 || maximumLookupBytes < 0)
            throw new IllegalArgumentException("Negative regional lookup limit/index");
        long handle = enter();
        try {
            return openRouteValue(handle, profile, search, guide, index, body, window, provider,
                                  limits, maximumLookupBytes);
        } finally {
            leave();
        }
    }
    /** Prepare one resolved window using the live route's cached path and lookup grant. */
    public RouteBuild openRoute(NativeProfile profile, NativeRegistries search,
                                NativeRegionalRouteQuery query, long index,
                                Revision window, Provider provider, Limits limits,
                                long maximumLookupBytes) {
        profile.checkOpen();
        search.checkOpen();
        Objects.requireNonNull(query);
        Objects.requireNonNull(window);
        Objects.requireNonNull(provider);
        Objects.requireNonNull(limits);
        if (index < 0 || maximumLookupBytes < 0)
            throw new IllegalArgumentException("Negative regional lookup limit/index");
        long handle = enter();
        try {
            return openQueryRouteValue(handle, profile, search, query, index, window, provider,
                                       limits, maximumLookupBytes);
        } finally {
            leave();
        }
    }
    /** Refine a live route using the public declared-region callback and its transfer cap. */
    public RouteBuild openDeclaredRoute(NativeProfile profile, NativeRegistries search,
                                        NativeRegionalRouteQuery query, long index, Revision window,
                                        RegionalRefinement.Provider provider, Limits limits,
                                        long maximumLookupBytes, long maximumTransferBytes) {
        return openDeclaredRoute(profile, search, query, index, window, provider, limits,
                                 maximumLookupBytes, maximumTransferBytes, null);
    }
    /** The first window uses a new guide to the original destination and a confirmed stop. */
    public RouteBuild openDeclaredFromStop(NativeProfile profile, NativeRegistries search,
                                          NativeRegionalRouteQuery query, Revision window,
                                          RegionalRefinement.Provider provider, Limits limits,
                                          long maximumLookupBytes, long maximumTransferBytes,
                                          Departure departure) {
        return openDeclaredRoute(profile, search, query, 0, window, provider, limits,
                                 maximumLookupBytes, maximumTransferBytes, restart(departure));
    }
    private RouteBuild openDeclaredRoute(NativeProfile profile, NativeRegistries search,
                                         NativeRegionalRouteQuery query, long index, Revision window,
                                         RegionalRefinement.Provider provider, Limits limits,
                                         long maximumLookupBytes, long maximumTransferBytes,
                                         Restart restart) {
        profile.checkOpen();
        search.checkOpen();
        Objects.requireNonNull(query);
        Objects.requireNonNull(window);
        Objects.requireNonNull(provider);
        Objects.requireNonNull(limits);
        if (index < 0 || maximumLookupBytes < 0 || maximumTransferBytes < 0)
            throw new IllegalArgumentException("Negative regional limit/index");
        long handle = enter();
        try {
            return openDeclaredRouteValue(handle, profile, search, query, index, window, provider,
                                          limits, maximumLookupBytes, maximumTransferBytes, restart);
        } finally {
            leave();
        }
    }
    /** Refine using the regional Ground or Volume geometry supplied by the host. */
    public RouteBuild openGeometryRoute(NativeProfile profile, NativeRegistries search,
                                        NativeRegionalRouteQuery query, long index, Revision window,
                                        RegionalGeometry.Provider provider, Limits limits,
                                        long maximumLookupBytes, long maximumTransferBytes) {
        return openGeometryRoute(profile, search, query, index, window, provider, limits,
                                 maximumLookupBytes, maximumTransferBytes, null);
    }
    public RouteBuild openGeometryFromStop(NativeProfile profile, NativeRegistries search,
                                          NativeRegionalRouteQuery query, Revision window,
                                          RegionalGeometry.Provider provider, Limits limits,
                                          long maximumLookupBytes, long maximumTransferBytes,
                                          Departure departure) {
        return openGeometryRoute(profile, search, query, 0, window, provider, limits,
                                 maximumLookupBytes, maximumTransferBytes, restart(departure));
    }
    private RouteBuild openGeometryRoute(NativeProfile profile, NativeRegistries search,
                                         NativeRegionalRouteQuery query, long index, Revision window,
                                         RegionalGeometry.Provider provider, Limits limits,
                                         long maximumLookupBytes, long maximumTransferBytes,
                                         Restart restart) {
        profile.checkOpen();
        search.checkOpen();
        Objects.requireNonNull(query);
        Objects.requireNonNull(window);
        Objects.requireNonNull(provider);
        Objects.requireNonNull(limits);
        if (index < 0 || maximumLookupBytes < 0 || maximumTransferBytes < 0)
            throw new IllegalArgumentException("Negative regional limit/index");
        long handle = enter();
        try {
            return openGeometryRouteValue(handle, profile, search, query, index, window, provider,
                                          limits, maximumLookupBytes, maximumTransferBytes, restart);
        } finally {
            leave();
        }
    }
    private static Restart restart(Departure departure) {
        if (!(BoundExecution.nativeOwner(departure.previous()) instanceof NativePlan previous))
            throw new IllegalArgumentException("A regional plan execution is required");
        var connector = departure.catalogueConnector()
                            .map(value
                                 -> new Connector(value.movement().model(), null, value.duration(),
                                                  value.movement().key()))
                            .or(()
                                    -> departure.connector().map(
                                        value
                                        -> new Connector(value.model(),
                                                         MovementValues.description(
                                                             value, OptionalDouble.empty(), false,
                                                             Optional.empty()),
                                                         value.duration(), null)));
        return new Restart(previous, departure.observation(), connector);
    }
    static NativeProfile refinementProfile(RegionalRefinementInput input) {
        return switch (input) {
            case RegionalRefinement.Profiled resolved -> NativeProfile.nativeValue(resolved.profile());
            case RegionalRefinement explicit -> {
                Objects.requireNonNull(explicit.settings().strategy());
                yield null;
            }
        };
    }
    static NativeRegistries refinementSearch(RegionalRefinementInput input) {
        return input instanceof RegionalRefinement.Profiled resolved
            ? resolved.searchRegistry().map(BoundSearchRegistry::nativeValue).orElse(null)
            : null;
    }
    public RouteBuild refinePhysical(NativeRegionalRouteQuery query, long index,
                                     RegionalRefinementInput input, RegionalRefinement.Provider declared,
                                     RegionalGeometry.Provider geometry, Departure departure) {
        Objects.requireNonNull(query);
        var profile = refinementProfile(input);
        var search = refinementSearch(input);
        if (index < 0 || (declared == null) == (geometry == null))
            throw new IllegalArgumentException("Invalid regional step or provider");
        long handle = enter();
        try {
            return refinePhysicalValue(handle, query, index, input, profile, search, declared,
                                       geometry, departure == null ? null : restart(departure));
        } finally {
            leave();
        }
    }
    public RouteBuild refineRepair(NativeRegionalRouteQuery query, long index, Revision window,
                                   RegionalRefinement.Provider provider) {
        return refineRepair(query, index, window, Objects.requireNonNull(provider), null, null, 0);
    }
    public RouteBuild refineRepairGeometry(NativeRegionalRouteQuery query, long index, Revision window,
                                           RegionalGeometry.Provider provider) {
        return refineRepair(query, index, window, null, Objects.requireNonNull(provider), null, 0);
    }
    public RouteBuild refineRepairFromStop(NativeRegionalRouteQuery query, long anchor,
                                           Revision window, RegionalRefinement.Provider provider,
                                           Departure departure) {
        return refineRepair(query, 0, window, Objects.requireNonNull(provider), null,
                            restart(Objects.requireNonNull(departure)), anchor);
    }
    public RouteBuild refineRepairGeometryFromStop(NativeRegionalRouteQuery query, long anchor,
                                                   Revision window,
                                                   RegionalGeometry.Provider provider,
                                                   Departure departure) {
        return refineRepair(query, 0, window, null, Objects.requireNonNull(provider),
                            restart(Objects.requireNonNull(departure)), anchor);
    }
    private RouteBuild refineRepair(NativeRegionalRouteQuery query, long index, Revision window,
                                    RegionalRefinement.Provider declared,
                                    RegionalGeometry.Provider geometry, Restart restart,
                                    long anchor) {
        Objects.requireNonNull(query);
        Objects.requireNonNull(window);
        if (index < 0)
            throw new IllegalArgumentException("Negative regional step index");
        long handle = enter();
        try {
            return refineRepairValue(handle, query, index, window, declared, geometry, restart,
                                     anchor);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        if (!destroyValue(handle))
            throw failure(Status.AUTHORITY_UNRESOLVED);
    }
    private static native long controlBytesValue();
    private static native long providerBytesValue();
    private static native Build createValue(MovementWorld world, long maximumHandleBytes,
                                            long maximumRegionalBytes, boolean exclusiveClose);
    private static native long residentBytesValue(long handle);
    private static native NativePlan.Build openValue(long handle, NativeProfile profile,
                                                     NativeRegistries search,
                                                     RegionalRequest request, Provider provider,
                                                     Limits limits);
    private static native NativePlan.Build
    openRouteValue(long handle, NativeProfile profile, NativeRegistries search,
                   NativeRegionalGuide guide, long index, long body, Revision window,
                   Provider provider, Limits limits, long maximumLookupBytes);
    private static native RouteBuild
    openQueryRouteValue(long handle, NativeProfile profile, NativeRegistries search,
                        NativeRegionalRouteQuery query, long index, Revision window,
                        Provider provider, Limits limits, long maximumLookupBytes);
    private static native RouteBuild
    openDeclaredRouteValue(long handle, NativeProfile profile, NativeRegistries search,
                           NativeRegionalRouteQuery query, long index, Revision window,
                           RegionalRefinement.Provider provider, Limits limits,
                           long maximumLookupBytes, long maximumTransferBytes, Restart restart);
    private static native RouteBuild
    openGeometryRouteValue(long handle, NativeProfile profile, NativeRegistries search,
                           NativeRegionalRouteQuery query, long index, Revision window,
                           RegionalGeometry.Provider provider, Limits limits,
                           long maximumLookupBytes, long maximumTransferBytes, Restart restart);
    private static native RouteBuild refineRepairValue(long handle, NativeRegionalRouteQuery query,
                                                       long index, Revision window,
                                                       RegionalRefinement.Provider declared,
                                                       RegionalGeometry.Provider geometry,
                                                       Restart restart, long anchor);
    private static native RouteBuild refinePhysicalValue(
        long handle, NativeRegionalRouteQuery query, long index, RegionalRefinementInput input,
        NativeProfile profile, NativeRegistries search, RegionalRefinement.Provider declared,
        RegionalGeometry.Provider geometry, Restart restart);
    private static native boolean destroyValue(long handle);
}
