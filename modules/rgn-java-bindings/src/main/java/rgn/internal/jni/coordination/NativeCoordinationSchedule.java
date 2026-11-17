// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.coordination;

import java.util.List;
import java.util.Objects;
import rgn.coordination.CoordinationReplay;
import rgn.coordination.CoordinationSchedule;
import rgn.internal.jni.navigation.search.BoundSearchRegistry;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeOwner;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

public final class NativeCoordinationSchedule extends NativeOwner implements CoordinationSchedule {
    private final CoordinationReplay replay = new NativeCoordinationReplay(this);

    private NativeCoordinationSchedule(long address) { super(address); }

    public static Build open(World world, Revision revision, List<Route> routes, Settings settings,
                             SearchStrategy strategy, Limits limits) {
        return openValue(world, revision, routes, settings, strategy, null, null, limits);
    }

    public static Build open(World world, Revision revision, List<Route> routes, Settings settings,
                             String strategyKey, SearchRegistry registry, Limits limits) {
        return openValue(world, revision, routes, settings, null,
                         Objects.requireNonNull(strategyKey),
                         BoundSearchRegistry.nativeValue(registry), limits);
    }

    @Override
    public Search read() {
        long address = enter();
        try {
            return readValue(address);
        } finally {
            leave();
        }
    }
    @Override
    public Search advance(long maximumExpansions) {
        if (maximumExpansions < 0)
            throw new IllegalArgumentException("Negative calendar expansion slice");
        long address = enter();
        try {
            return advanceValue(address, maximumExpansions);
        } finally {
            leave();
        }
    }
    @Override
    public Availability select() {
        long address = enter();
        try {
            return selectValue(address);
        } finally {
            leave();
        }
    }
    @Override
    public SlotRead slot(long index) {
        if (index < 0)
            throw new IllegalArgumentException("Negative slot index");
        long address = enter();
        try {
            return slotValue(address, index);
        } finally {
            leave();
        }
    }

    @Override
    public CoordinationReplay replay() {
        checkOpen();
        return replay;
    }
    @Override
    protected void destroy(long address) {
        destroyValue(address);
    }

    private static final class Callbacks extends NativeCallback {
        private static Revision revision(World world) { return world.revision(); }
        private static Availability exhaustion(World world) { return world.exhaustion(); }
        private static Check check(World world, Slot slot, long token) {
            try (var context = NativeQueryContext.open(token)) {
                return world.check(slot, context);
            } catch (NativeQueryContext.ResourceRefusal refusal) {
                return new Check(Availability.MEMORY_LIMIT, false);
            }
        }
    }

    private static native Build openValue(World world, Revision revision, List<Route> routes,
                                          Settings settings, SearchStrategy strategy,
                                          String strategyKey, NativeRegistries registry,
                                          Limits limits);
    private static native Search readValue(long address);
    private static native Search advanceValue(long address, long maximumExpansions);
    private static native Availability selectValue(long address);
    private static native SlotRead slotValue(long address, long index);
    private static native void destroyValue(long address);
}
