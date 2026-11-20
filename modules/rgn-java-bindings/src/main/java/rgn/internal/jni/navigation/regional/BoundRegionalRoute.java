// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.List;
import java.util.Objects;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.internal.jni.navigation.search.QueryReports;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalGeometry;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.regional.RegionalRefinementInput;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchRegistry;
import rgn.support.Revision;
import rgn.support.Status;

/** Regional facade over the native guide, physical plans and execution owners. */
public final class BoundRegionalRoute implements RegionalRoute {
    private final NativeRegionalRouteQuery query;
    private final NativeRegionalWorld repairWorld;
    private final long maximumPathBytes;

    private BoundRegionalRoute(NativeRegionalRouteQuery query, NativeRegionalWorld repairWorld,
                               long maximumPathBytes) {
        this.query = query;
        this.repairWorld = repairWorld;
        this.maximumPathBytes = maximumPathBytes;
    }
    public static RegionalRoute open(Input input, Host host) {
        return bind(NativeRegionalRouteQuery.open(input, host), input, null);
    }
    public static RegionalRoute open(RegisteredInput input, Host host, SearchRegistry search) {
        return bind(
            NativeRegionalRouteQuery.open(input, host, BoundSearchRegistry.nativeValue(search)),
            input, null);
    }
    public static RegionalRoute openRepair(Input input, Host host, RepairSettings settings,
                                           RegionalWorld world) {
        var owner = NativeRegionalWorld.require(world);
        return bind(NativeRegionalRouteQuery.openRepair(input, host, settings, owner), input, owner);
    }
    public static RegionalRoute openRepair(RegisteredInput input, Host host,
                                           RepairSettings settings, RegionalWorld world,
                                           SearchRegistry search) {
        var owner = NativeRegionalWorld.require(world);
        return bind(NativeRegionalRouteQuery.openRepair(input, host, settings, owner,
                                                        BoundSearchRegistry.nativeValue(search)),
                    input, owner);
    }
    private static RegionalRoute bind(NativeRegionalRouteQuery.Build build, Request input,
                                      NativeRegionalWorld repairWorld) {
        var owner = build.query().orElseThrow(() -> failure(build.status(), build.work(), null));
        try {
            return new BoundRegionalRoute(owner, repairWorld, input.limits().maximumPathBytes());
        } catch (RuntimeException | Error failure) {
            owner.close();
            throw failure;
        }
    }
    private NativeRegionalWorld repairWorld() {
        query.checkOpen();
        if (repairWorld == null)
            throw new IllegalStateException("RGN route has no repair view");
        return repairWorld;
    }
    private static Report report(NativeRegionalRouteQuery.Report value) {
        var search = value.search();
        var stats = search.statistics();
        return new Report(QueryReports.phase(search.status()), value.topology(), search.pathSize(),
                          value.work(), stats.sourceCalls(), stats.expansions(), stats.peakBytes(),
                          search.cost());
    }
    private static RepairUpdate update(NativeRegionalRouteQuery.RepairUpdate value) {
        return new RepairUpdate(value.status(), report(value.guide()));
    }
    @Override public RepairUpdate restartRepair(long start) {
        repairWorld();
        return update(query.restartRepair(start));
    }
    @Override
    public RepairUpdate refreshRepair() {
        repairWorld();
        return update(query.refreshRepair());
    }
    @Override public RepairUpdate exclude(NavigationPlan failed) {
        repairWorld();
        return update(query.exclude(BoundPlan.nativeValue(failed)));
    }
    @Override public Report report() { return report(query.report()); }
    @Override public Report advance(long expansions) { return report(query.advance(expansions)); }
    @Override public PathCopy copyPath() {
        var previous = report();
        if (previous.pathSteps() > Integer.MAX_VALUE)
            return new PathCopy(Status.MEMORY_LIMIT, previous, List.of());
        return copyPathPage(0, (int)previous.pathSteps(), maximumPathBytes);
    }
    @Override
    public PathCopy copyPathPage(long offset, int maximumSteps, long maximumBytes) {
        var copied = query.copyPage(offset, maximumSteps, maximumBytes);
        return new PathCopy(copied.status(), report(), copied.steps());
    }
    @Override public Resolution resolve(long index, Revision window, long maximumLookupBytes) {
        var resolved = query.resolve(index, window, maximumLookupBytes);
        return new Resolution(resolved.status(), report(), resolved.step());
    }
    @Override
    public Resolution resolveSelected(long index, Revision window, long maximumLookupBytes,
                                      NavigationProfile profile) {
        var resolved =
            query.resolve(index, window, maximumLookupBytes, NativeProfile.nativeValue(profile));
        return new Resolution(resolved.status(), report(), resolved.step());
    }
    @Override public Status publishRevision(Revision topology) { return query.publishRevision(topology); }
    @Override public void close() { query.close(); }

    @Override
    public RegionalRefinement.Result refine(long index, RegionalRefinementInput input,
                                            RegionalRefinement.Provider provider,
                                            MovementValidator validator) {
        query.checkOpen();
        try (var world = NativeRegionalWorld.open(input.world(), input.gravity(), validator, false)) {
            return refine(index, input, Objects.requireNonNull(provider), null, world, null);
        }
    }
    @Override
    public RegionalRefinement.Result refineInWorld(long index, RegionalRefinementInput input,
                                                   RegionalRefinement.Provider provider,
                                                   RegionalWorld world) {
        return refine(index, input, Objects.requireNonNull(provider), null, world, null);
    }
    @Override
    public RegionalRefinement.Result refineSource(long index, RegionalRefinementInput input,
                                                  RegionalRefinement.SourceProvider provider,
                                                  RegionalWorld world) {
        query.checkOpen();
        return plan(
            NativeRegionalWorld.require(world).refineSource(query, index, input, provider, null));
    }
    @Override
    public RegionalRefinement.Result
    refineSourceFromStop(RegionalRefinementInput input, RegionalRefinement.SourceProvider provider,
                         RegionalWorld world, Departure departure) {
        query.checkOpen();
        return plan(NativeRegionalWorld.require(world).refineSource(
            query, 0, input, provider, Objects.requireNonNull(departure)));
    }
    @Override
    public RegionalRefinement.Result refineFromStop(RegionalRefinementInput input,
                                                    RegionalRefinement.Provider provider,
                                                    RegionalWorld world, Departure departure) {
        return refine(0, input, Objects.requireNonNull(provider), null, world,
                      Objects.requireNonNull(departure));
    }
    @Override
    public RegionalRefinement.Result refineGeometry(long index, RegionalRefinementInput input,
                                                     RegionalGeometry.Provider provider,
                                                     RegionalWorld world) {
        return refine(index, input, null, Objects.requireNonNull(provider), world, null);
    }
    @Override
    public RegionalRefinement.Result refineGeometryFromStop(RegionalRefinementInput input,
                                                             RegionalGeometry.Provider provider,
                                                             RegionalWorld world,
                                                             Departure departure) {
        return refine(0, input, null, Objects.requireNonNull(provider), world,
                      Objects.requireNonNull(departure));
    }
    private RegionalRefinement.Result refine(long index, RegionalRefinementInput input,
                                             RegionalRefinement.Provider declared,
                                             RegionalGeometry.Provider geometry,
                                             RegionalWorld world, Departure departure) {
        query.checkOpen();
        return plan(NativeRegionalWorld.require(world)
                        .refinePhysical(query, index, input, declared, geometry, departure));
    }
    @Override
    public RegionalRefinement.Result refineRepair(long index, Revision window,
                                                   RegionalRefinement.Provider provider) {
        return plan(repairWorld().refineRepair(query, index, window, provider));
    }
    @Override
    public RegionalRefinement.Result refineRepairGeometry(long index, Revision window,
                                                           RegionalGeometry.Provider provider) {
        return plan(repairWorld().refineRepairGeometry(query, index, window, provider));
    }
    @Override
    public RegionalRefinement.Result
    refineRepairSource(long index, Revision window, RegionalRefinement.SourceProvider provider) {
        return plan(repairWorld().refineRepairSource(query, index, window, provider, null, 0));
    }
    @Override
    public RegionalRefinement.Result refineRepairFromStop(long anchor, Revision window,
                                                          RegionalRefinement.Provider provider,
                                                          Departure departure) {
        return plan(repairWorld().refineRepairFromStop(query, anchor, window, provider, departure));
    }
    @Override
    public RegionalRefinement.Result
    refineRepairGeometryFromStop(long anchor, Revision window, RegionalGeometry.Provider provider,
                                 Departure departure) {
        return plan(
            repairWorld().refineRepairGeometryFromStop(query, anchor, window, provider, departure));
    }
    @Override
    public RegionalRefinement.Result
    refineRepairSourceFromStop(long anchor, Revision window,
                               RegionalRefinement.SourceProvider provider, Departure departure) {
        return plan(repairWorld().refineRepairSource(query, 0, window, provider,
                                                     Objects.requireNonNull(departure), anchor));
    }
    private static RegionalRefinement.Result plan(NativeRegionalWorld.RouteBuild result) {
        var build = result.preparation().orElseThrow(
            () -> failure(result.lookupStatus(), result.lookupWork(), null));
        var facts = build.report();
        var owner = build.plan().orElseThrow(() -> {
            var cause = facts.failure().orElse(null);
            var missingRegion = result.missingRegion().orElse(null);
            if (facts.status() == Status.MISSING_DATA && missingRegion != null)
                return PlanningException.forMissingRegion(
                    new NavigationPlan.Report(facts.status(), facts.work(), 0, 0, 0),
                    cause, missingRegion);
            return failure(facts.status(), facts.work(), cause);
        });
        try {
            var plan = BoundPlan.adoptStandalone(owner);
            return new RegionalRefinement.Result(plan, result.finalStep(),
                result.detailResidentBytes(), result.detailPeakBytes(), result.lookupWork());
        } catch (RuntimeException | Error failure) {
            owner.close();
            throw failure;
        }
    }
    private static PlanningException failure(Status status, long work, Throwable cause) {
        return new PlanningException(new NavigationPlan.Report(status, work, 0, 0, 0), cause);
    }
}
