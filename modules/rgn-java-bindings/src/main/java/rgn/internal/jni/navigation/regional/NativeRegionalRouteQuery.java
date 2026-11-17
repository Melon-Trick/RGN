// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.search.RawValues;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalRoute.Host;
import rgn.navigation.regional.RegionalRoute.Input;
import rgn.navigation.regional.RegionalRoute.PathStep;
import rgn.navigation.regional.RegionalRoute.Request;
import rgn.navigation.regional.RegionalRoute.RegisteredInput;
import rgn.navigation.regional.RegionalRoute.Step;
import rgn.support.Revision;
import rgn.support.Status;

/** JNI projection of the kernel route search with the public callback vocabulary. */
public final class NativeRegionalRouteQuery extends NativeOwner {
    public record Report(Revision topology, RawValues.Search search, long work) {}
    public record Build(Status status, long work, Optional<NativeRegionalRouteQuery> query) {}
    public record Page(Status status, long pathSize, List<PathStep> steps, long work) {}
    public record Resolution(Status status, Optional<Step> step, long work) {}
    public record RepairSettings(Revision query, NativeProfile profile, NativeRegionalWorld world,
        NativeRegionalWorld.Limits physical, long maximumLookupBytes, long maximumTransferBytes,
        long maximumExclusions, long maximumExclusionBytes) {
        public RepairSettings {
            Objects.requireNonNull(query);
            Objects.requireNonNull(profile);
            Objects.requireNonNull(world);
            Objects.requireNonNull(physical);
            if (maximumLookupBytes < 0 || maximumTransferBytes < 0 || maximumExclusions < 0
                || maximumExclusionBytes < 0)
                throw new IllegalArgumentException("Negative regional repair limit");
        }
    }
    public record RepairUpdate(Status status, Report guide) {}

    private final PublicRegionalTopology topology;
    private NativeRegionalRouteQuery(long handle, PublicRegionalTopology topology) {
        super(handle);
        this.topology = topology;
    }
    public static Build open(Input input, Host host) {
        Objects.requireNonNull(input.strategy());
        return openValue(input, new PublicRegionalTopology(input, host), null, null, null, null,
                         null, null);
    }
    static Build open(RegisteredInput input, Host host, NativeRegistries search) {
        return openValue(input, new PublicRegionalTopology(input, host), null, null, null, null,
                         null, search);
    }
    public static Build openRepair(Input input, Host host, RepairSettings settings) {
        Objects.requireNonNull(input.strategy());
        return openValue(input, new PublicRegionalTopology(input, host),
                         Objects.requireNonNull(settings), null, null, null, null, null);
    }
    public static Build openRepair(Input input, Host host,
                                   RegionalRoute.RepairSettings settings,
                                   NativeRegionalWorld world) {
        Objects.requireNonNull(input.strategy());
        return openRepair(input, host, settings, world, null);
    }
    static Build openRepair(Request input, Host host, RegionalRoute.RepairSettings settings,
                            NativeRegionalWorld world, NativeRegistries guideSearch) {
        var profile = NativeRegionalWorld.refinementProfile(settings.physical());
        var search = NativeRegionalWorld.refinementSearch(settings.physical());
        Objects.requireNonNull(world).checkOpen();
        return openValue(input, new PublicRegionalTopology(input, host), null, settings, world,
                         profile, search, guideSearch);
    }
    public RepairUpdate restartRepair(long start) {
        long handle = enter();
        try {
            return restartValue(handle, start);
        } finally {
            leave();
        }
    }
    public RepairUpdate exclude(NativePlan failed) {
        long handle = enter();
        try {
            return excludeValue(handle, Objects.requireNonNull(failed));
        } finally {
            leave();
        }
    }
    public Report report() { return advance(0); }
    public Report advance(long expansions) {
        if (expansions < 0)
            throw new IllegalArgumentException("Negative regional expansion limit");
        long handle = enter();
        try {
            return advanceValue(handle, expansions);
        } finally {
            leave();
        }
    }
    public Page copyPage(long offset, int maximumSteps, long maximumBytes) {
        if (offset < 0 || maximumSteps < 0 || maximumBytes < 0)
            throw new IllegalArgumentException("Negative regional page limit");
        long handle = enter();
        try {
            return copyPageValue(handle, offset, maximumSteps, maximumBytes);
        } finally {
            leave();
        }
    }
    public Resolution resolve(long index, Revision window, long maximumLookupBytes) {
        if (index < 0 || maximumLookupBytes < 0)
            throw new IllegalArgumentException("Negative regional lookup limit");
        long handle = enter();
        try {
            return resolveValue(handle, index, Objects.requireNonNull(window), maximumLookupBytes);
        } finally {
            leave();
        }
    }
    public Status publishRevision(Revision next) {
        Objects.requireNonNull(next);
        long handle = enter();
        try {
            var current = topology.revision();
            if (next.identity() == 0 || next.revision() == 0)
                return Status.INVALID;
            if (next.identity() != current.identity() ||
                Long.compareUnsigned(next.revision(), current.revision()) <= 0)
                return Status.STALE;
            invalidateValue(handle);
            topology.publish(next);
            return Status.READY;
        } finally {
            leave();
        }
    }
    private static Page page(Status status, long count, PathStep[] steps, long work) {
        return new Page(status, count, steps == null ? List.of() : List.of(steps), work);
    }
    @Override protected void destroy(long handle) {
        if (!destroyValue(handle))
            throw new IllegalStateException("A regional refinement still holds the repair view");
    }
    private static native Build openValue(Request input, PublicRegionalTopology topology,
                                          RepairSettings repair,
                                          RegionalRoute.RepairSettings publicRepair,
                                          NativeRegionalWorld world, NativeProfile profile,
                                          NativeRegistries localSearch,
                                          NativeRegistries guideSearch);
    private static native RepairUpdate restartValue(long handle, long start);
    private static native RepairUpdate excludeValue(long handle, NativePlan failure);
    private static native Report advanceValue(long handle, long expansions);
    private static native Page copyPageValue(long handle, long offset, int maximumSteps,
                                             long maximumBytes);
    private static native Resolution resolveValue(long handle, long index, Revision window,
                                                   long maximumLookupBytes);
    private static native void invalidateValue(long handle);
    private static native boolean destroyValue(long handle);
}
