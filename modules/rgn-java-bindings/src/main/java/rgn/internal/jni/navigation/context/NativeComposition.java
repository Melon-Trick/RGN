// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.ground.NativeGroundMesh;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationSourceComposition.Limits;
import rgn.navigation.context.NavigationSourceComposition.Port;
import rgn.navigation.context.NavigationSourceComposition.SelectionBudget;
import rgn.navigation.context.NavigationSourceComposition.SelectionMode;
import rgn.navigation.context.NavigationSourceComposition.Transfer;
import rgn.navigation.ground.GroundSampling;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.Status;

/** Borrowed descriptors for NavigationBuilder::composition/capture. No Java graph/calculation.
 * NativeContext captures the actual owners and tables during its factory call. */
public final class NativeComposition {
    private NativeComposition() {}
    /** Required fixed native controls, excluding shared_ptr/JNI/host/allocator metadata.
     * A used Ground domain acquires at most one new sampler per opening. */
    public record Controls(long providerBytes, long samplerBytes) {}
    public record ProviderLimits(long maximumProviderBytes, long maximumSamplerBytes) {
        public ProviderLimits {
            if (maximumProviderBytes < 0 || maximumSamplerBytes < 0)
                throw new IllegalArgumentException("Negative sampling control limit");
        }
    }
    public record
        Ground(NativeGroundMesh geometry, GroundSource source, GroundSampling.Provider sampling,
               ProviderLimits controls, List<String> movements) {
        public Ground {
            Objects.requireNonNull(geometry);
            Objects.requireNonNull(source);
            Objects.requireNonNull(sampling);
            Objects.requireNonNull(controls);
            Objects.requireNonNull(movements);
        }
    }
    public record
        Volume(NativeVolume geometry, List<Variant> variants, VolumeSource source, Vec3 translation,
               Optional<PlacementRotation> frame, List<String> movements) {
        public Volume {
            Objects.requireNonNull(geometry);
            Objects.requireNonNull(variants);
            Objects.requireNonNull(source);
            Objects.requireNonNull(translation);
            Objects.requireNonNull(frame);
            Objects.requireNonNull(movements);
        }
    }
    public record Input(Optional<Ground> ground, Optional<Volume> volume, List<Port> ports,
                        List<Transfer> transfers, Domain initialDomain, Domain terminalDomain,
                        Limits limits) {
        public Input {
            Objects.requireNonNull(ground);
            Objects.requireNonNull(volume);
            Objects.requireNonNull(ports);
            Objects.requireNonNull(transfers);
            Objects.requireNonNull(initialDomain);
            Objects.requireNonNull(terminalDomain);
            Objects.requireNonNull(limits);
        }
    }
    /** Pure platform-size information, no native capability or owner. */
    public static Controls controls() { return controlsValue(); }
    public static NavigationSourceComposition.SelectionCheck
    checkSelection(NavigationSourceComposition input, NavigationProfile profile, SelectionMode mode,
                   SelectionBudget budget) {
        Objects.requireNonNull(mode);
        Objects.requireNonNull(budget);
        var result =
            checkSelection(input, NativeProfile.nativeValue(profile), mode == SelectionMode.REPAIR,
                           budget.work(), budget.inputBytes());
        return new NavigationSourceComposition.SelectionCheck(result.status(), result.work());
    }

    public record SelectionCheck(Status status, long work) {}
    public static SelectionCheck checkSelection(NavigationSourceComposition input, NativeProfile profile,
                                                boolean repair, long work, long inputBytes) {
        return checkSelectionValue(input, profile, repair, work, inputBytes);
    }
    private static native Controls controlsValue();
    private static native SelectionCheck checkSelectionValue(NavigationSourceComposition input,
                                                            NativeProfile profile, boolean repair,
                                                            long work, long inputBytes);
}
