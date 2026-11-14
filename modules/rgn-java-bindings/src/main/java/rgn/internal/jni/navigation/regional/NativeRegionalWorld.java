// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.regional;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Rotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.navigation.context.NativeContext.SourceLimits;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementWorld;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Shared world identity and bounded regional PMR, never an execution authority.
 * Plans retain these roots after this handle closes; search/execution grants stay per plan. */
public final class NativeRegionalWorld extends NativeOwner {
    public record Build(Status status, long handleBytes, Optional<NativeRegionalWorld> world) {}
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
    private NativeRegionalWorld(long handle) { super(handle); }
    public static long controlBytes() { return controlBytesValue(); }
    public static long providerBytes() { return providerBytesValue(); }
    public static Build create(MovementWorld world, long maximumHandleBytes,
                               long maximumRegionalBytes) {
        Objects.requireNonNull(world);
        if (maximumHandleBytes < 0 || maximumRegionalBytes < 0)
            throw new IllegalArgumentException("Negative regional world limit");
        return createValue(world, maximumHandleBytes, maximumRegionalBytes);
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
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native long controlBytesValue();
    private static native long providerBytesValue();
    private static native Build createValue(MovementWorld world, long maximumHandleBytes,
                                            long maximumRegionalBytes);
    private static native long residentBytesValue(long handle);
    private static native NativePlan.Build openValue(long handle, NativeProfile profile,
                                                     NativeRegistries search,
                                                     RegionalRequest request, Provider provider,
                                                     Limits limits);
    private static native void destroyValue(long handle);
}
