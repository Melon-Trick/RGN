// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.internal.jni.navigation.NavigationValues.Problem;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.search.FactoryValues.Selection;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.navigation.source.MovementSource;

/** Actual captured NavigationContext for Ground, Volume and composed domains.
 * The coherent public factory cutover remains open. */
public final class NativeContext extends NativeOwner {
    /** Native control and logical conversion sizes, excluding JVM/host/allocator storage. */
    public record SourceControls(long controlBytes, long nodeBytes, long lookupBytes,
                                 long presenceBytes, long statusBytes, long transitionBytes) {}
    public record SourceLimits(long maximumControlBytes, long maximumScratchBytes,
                               long maximumCallbackBytes) {
        public SourceLimits {
            if (maximumControlBytes < 0 || maximumScratchBytes < 0 || maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative source limit");
        }
    }
    public record SourceSetup(MovementSource topology, NativeCatalogue models, long initial,
                              long terminal, SourceLimits limits) {
        public SourceSetup {
            Objects.requireNonNull(topology);
            Objects.requireNonNull(models);
            Objects.requireNonNull(limits);
        }
    }
    public record
        Limits(long maximumChoices, long maximumDurations, long maximumVariants, long maximumBytes,
               long inputBytes, long work, long maximumHandleBytes, boolean copiedInputsOnly) {
        public Limits(long maximumChoices, long maximumDurations, long maximumVariants,
                      long maximumBytes, long inputBytes, long work, long maximumHandleBytes) {
            this(maximumChoices, maximumDurations, maximumVariants, maximumBytes, inputBytes, work,
                 maximumHandleBytes, false);
        }
        public Limits {
            if (maximumChoices < 0 || maximumDurations < 0 || maximumVariants < 0 ||
                maximumBytes < 0 || inputBytes < 0 || work < 0 || maximumHandleBytes < 0)
                throw new IllegalArgumentException("Negative context limit");
        }
    }
    /** New native capture only; inherited geometry/model/registry payload is excluded. */
    public record
        Statistics(long work, long choices, long durations, long variants, long residentBytes,
                   long peakBytes, long quotaControlBytes, long contextControlBytes) {}
    public record Report(Status status, Problem problem, long work, long conversionPeakBytes,
                         long handleBytes, Statistics statistics) {}
    public record Build(Report report, Optional<NativeContext> context) {}

    public record Choice(NativeModel model, double maximumDistance, double duration) {
        public Choice { Objects.requireNonNull(model); }
    }
    public record ConfigurationSetup(Revision revision, NativeProfile.Settings settings,
                                     long maximumKeyBytes, long maximumPasses, long maximumWeights,
                                     NativeProfile.ResolutionLimits resolution) {
        public ConfigurationSetup {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(settings);
            Objects.requireNonNull(resolution);
            if (maximumKeyBytes < 0 || maximumPasses < 0 || maximumWeights < 0)
                throw new IllegalArgumentException("Negative configuration conversion limit");
        }
    }
    public record ConfigurationBuild(Status status, long work, long conversionPeakBytes,
                                     Optional<Configuration> configuration) {}
    /** One resolved configuration, shared by a context only after input capture succeeds. */
    public static final class Configuration extends NativeOwner {
        private Configuration(long handle) { super(handle); }
        @Override
        protected void destroy(long handle) {
            destroyConfigurationValue(handle);
        }
    }
    public record Standalone(Configuration configuration, List<Choice> choices) {
        public Standalone {
            Objects.requireNonNull(configuration);
            Objects.requireNonNull(choices);
        }
    }
    public static ConfigurationBuild prepareConfiguration(ConfigurationSetup setup, long bytes,
                                                          long work) {
        if (bytes < 0 || work < 0)
            throw new IllegalArgumentException("Negative configuration limit");
        return prepareConfigurationValue(Objects.requireNonNull(setup), bytes, work);
    }

    public record GroundSetup(GroundSource source, long maximumSamplerBytes) {
        public GroundSetup {
            Objects.requireNonNull(source);
            if (maximumSamplerBytes < 0)
                throw new IllegalArgumentException("Negative sampler limit");
        }
    }
    private NativeContext(long handle) { super(handle); }
    public static ContextControls controls() { return controlsValue(); }
    public static long choiceBytes() { return choiceBytesValue(); }
    private static Selection both(NativeRegistries registries) {
        var owner = Optional.of(Objects.requireNonNull(registries));
        return new Selection(owner, owner);
    }
    public static SourceControls sourceControls() { return sourceControlsValue(); }
    public static Build source(SourceSetup setup, NativeRegistries registries, Limits limits) {
        return source(setup, both(registries), limits);
    }
    public static Build source(SourceSetup setup, Selection registries, Limits limits) {
        return sourceValue(Objects.requireNonNull(setup), Objects.requireNonNull(registries),
                           Objects.requireNonNull(limits));
    }
    public static Build ground(NativeGroundMesh geometry, GroundSampling sampler,
                               GroundSetup source, NativeRegistries registries, Limits limits) {
        return ground(geometry, sampler, source, both(registries), limits);
    }
    public static Build ground(NativeGroundMesh geometry, GroundSampling sampler,
                               GroundSetup source, Selection registries, Limits limits) {
        return groundValue(Objects.requireNonNull(geometry), Objects.requireNonNull(sampler),
                           Objects.requireNonNull(source), Objects.requireNonNull(registries),
                           Objects.requireNonNull(limits), null);
    }
    public static Build ground(NativeGroundMesh geometry, GroundSampling sampler,
                               GroundSetup source, Selection registries, Limits limits,
                               Standalone input) {
        return groundValue(Objects.requireNonNull(geometry), Objects.requireNonNull(sampler),
                           Objects.requireNonNull(source), Objects.requireNonNull(registries),
                           Objects.requireNonNull(limits), Objects.requireNonNull(input));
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
    /** Fixed native controls for integrated roles created by this capture.
     * Excludes registry entries, allocation overhead and inherited custom registries. */
    public long registryControlBytes() {
        long handle = enter();
        try {
            return registryControlValue(handle);
        } finally {
            leave();
        }
    }
    public static Build composition(NativeComposition.Input input, NativeRegistries registries,
                                    Limits limits) {
        return composition(input, both(registries), limits);
    }
    public static Build composition(NativeComposition.Input input, Selection registries,
                                    Limits limits) {
        return compositionValue(Objects.requireNonNull(input), Objects.requireNonNull(registries),
                                Objects.requireNonNull(limits));
    }
    public static Build volume(NativeVolume geometry, List<Variant> variants, VolumeSource source,
                               NativeRegistries registries, Limits limits) {
        return volume(geometry, variants, source, both(registries), limits);
    }
    public static Build volume(NativeVolume geometry, List<Variant> variants, VolumeSource source,
                               Selection registries, Limits limits) {
        return volumeValue(Objects.requireNonNull(geometry), Objects.requireNonNull(variants),
                           Objects.requireNonNull(source), Objects.requireNonNull(registries),
                           Objects.requireNonNull(limits), null);
    }
    public static Build volume(NativeVolume geometry, List<Variant> variants, VolumeSource source,
                               Selection registries, Limits limits, Standalone input) {
        return volumeValue(Objects.requireNonNull(geometry), Objects.requireNonNull(variants),
                           Objects.requireNonNull(source), Objects.requireNonNull(registries),
                           Objects.requireNonNull(limits), Objects.requireNonNull(input));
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
    private static native ContextControls controlsValue();
    private static native long choiceBytesValue();
    public static native long smoothingSelectionBytes();
    public static native long linearFollowingInputBytes();
    public static native long orientedFollowingInputBytes();
    private static native ConfigurationBuild prepareConfigurationValue(ConfigurationSetup setup,
                                                                       long bytes, long work);
    private static native void destroyConfigurationValue(long handle);
    private static native SourceControls sourceControlsValue();
    private static native Build sourceValue(SourceSetup setup, Selection registries, Limits limits);
    private static native Build groundValue(NativeGroundMesh geometry, GroundSampling sampler,
                                            GroundSetup source, Selection registries, Limits limits,
                                            Standalone input);
    private static native long callbackControlValue(long handle);
    private static native long registryControlValue(long handle);
    private static native Build compositionValue(NativeComposition.Input input,
                                                 Selection registries, Limits limits);
    private static native Build volumeValue(NativeVolume geometry, List<Variant> variants,
                                            VolumeSource source, Selection registries,
                                            Limits limits, Standalone input);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native NativeAgentRequest.Build agentValue(long handle, long body,
                                                              long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
