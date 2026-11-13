// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.Status;

/** Actual captured NavigationContext for Ground, Volume and composed domains.
 * External geometry/custom sources and the coherent public factory cutover remain open. */
public final class NativeContext extends NativeOwner {
    public record Limits(long maximumChoices, long maximumDurations, long maximumVariants,
                         long maximumBytes, long inputBytes, long work, long maximumHandleBytes) {
        public Limits {
            if (maximumChoices < 0 || maximumDurations < 0 || maximumVariants < 0 ||
                maximumBytes < 0 || inputBytes < 0 || work < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative context limit");
        }
    }
    /** New native capture only; inherited geometry/model/registry payload is excluded. */
    public record Statistics(long work, long choices, long durations, long variants,
                             long residentBytes, long peakBytes, long quotaControlBytes) {}
    public record Report(Status status, Problem problem, long work, long conversionPeakBytes,
                         long handleBytes, Statistics statistics) {}
    public record Build(Report report, Optional<NativeContext> context) {}

    public record GroundSetup(GroundSource source, long maximumSamplerBytes) {
        public GroundSetup {
            Objects.requireNonNull(source);
            if (maximumSamplerBytes < 0)
                throw new IllegalArgumentException("Negative sampler limit");
        }
    }
    private NativeContext(long handle) { super(handle); }
    public static Build ground(NativeGroundMesh geometry, GroundSampling sampler,
                               GroundSetup source, NativeRegistries registries, Limits limits) {
        return groundValue(Objects.requireNonNull(geometry), Objects.requireNonNull(sampler),
                           Objects.requireNonNull(source), Objects.requireNonNull(registries),
                           Objects.requireNonNull(limits));
    }
    /** Native callback adapter/control only; JNI/VM and inherited payload are excluded. */
    public long callbackControlBytes() {
        long handle = enter();
        try {
            return callbackControlValue(handle);
        } finally {
            leave();
        }
    }
    public static Build composition(NativeComposition.Input input, NativeRegistries registries,
                                    Limits limits) {
        return compositionValue(Objects.requireNonNull(input), Objects.requireNonNull(registries),
                                Objects.requireNonNull(limits));
    }
    public static Build volume(NativeVolume geometry, List<Variant> variants, VolumeSource source,
                               NativeRegistries registries, Limits limits) {
        return volumeValue(Objects.requireNonNull(geometry), Objects.requireNonNull(variants),
                           Objects.requireNonNull(source), Objects.requireNonNull(registries),
                           Objects.requireNonNull(limits));
    }
    public Build share(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative context handle limit");
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public NativeAgentRequest.Build agent(long body, long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative agent handle limit");
        long handle = enter();
        try {
            return agentValue(handle, body, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build groundValue(NativeGroundMesh geometry, GroundSampling sampler,
                                            GroundSetup source, NativeRegistries registries,
                                            Limits limits);
    private static native long callbackControlValue(long handle);
    private static native Build compositionValue(NativeComposition.Input input,
                                                 NativeRegistries registries, Limits limits);
    private static native Build volumeValue(NativeVolume geometry, List<Variant> variants,
                                            VolumeSource source, NativeRegistries registries,
                                            Limits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native NativeAgentRequest.Build agentValue(long handle, long body,
                                                              long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
