// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.Optional;

import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;

/** Logical input admission; native conversion, staging, tables and VM storage are distinct. */
final class ProfileSetup {
    private ProfileSetup() {}
    record Budget(NativeProfile.SetupLimits limits, long bytes) {}
    // The simple public setup cap includes its logical assembly metadata.
    // On supported x64 targets this is eleven reference slots and four
    // counters. It does not include the C++ resolver's fixed internal objects.
    private static final long SIMPLE_INPUT_BYTES = (11L + 4) * Long.BYTES;
    private static long fixedInputBytes(BoundProfileBuilder builder) {
        return builder.composition == null ? SIMPLE_INPUT_BYTES
                                           : NativeProfile.controls().setupBytes();
    }
    static void preflight(BoundProfileBuilder builder, NavigationProfile.SetupLimits setup) {
        long bytes = builder.composition == null ? setup.inputBytes()
                                                 : builder.composition.settings.maximumWireBytes();
        if (fixedInputBytes(builder) > bytes)
            throw ProfileInputs.inputLimit();
        var common = builder.composition == null ? null : builder.composition.common();
        if (common == null || common.smoothing().isEmpty())
            preflight(builder.smoothing, bytes);
        if (common != null)
            common.smoothing().ifPresent(v -> preflight(v, bytes));
        if (builder.configuration != null)
            builder.configuration.smoothing().ifPresent(v -> preflight(v, bytes));
    }
    private static void preflight(PlanSmoothing.Settings value, long bytes) {
        if (value == null)
            return;
        int count = value.strategies().size();
        if (count > bytes / NativeProfile.controls().smoothingKeyBytes())
            throw ProfileInputs.inputLimit();
    }
    private static void followingCaps(Optional<NativeProfile.Overrides> input,
                                      Optional<NavigationProfile.ConfigurationLimits> caps) {
        if (caps.isEmpty() || input.flatMap(NativeProfile.Overrides::following).isEmpty())
            return;
        var value = input.orElseThrow().following().orElseThrow();
        long candidates =
            value.strategy().filter(v -> !v.isEmpty()).isEmpty() && !value.useSteeringProgram()
                ? 1
                : value.weights().size();
        if (candidates > caps.orElseThrow().maximumFollowingCandidates())
            throw ProfileInputs.inputLimit();
    }
    private static final class Payload {
        final long maximum;
        long bytes, passes, weights;
        Payload(long maximum) { this.maximum = maximum; }
        void add(long count, long width) {
            if (count < 0 || width < 0 || (width != 0 && count > (maximum - bytes) / width))
                throw ProfileInputs.inputLimit();
            bytes += count * width;
        }
        void key(String value, long maximumKey) {
            if (value.length() > maximum - bytes)
                throw ProfileInputs.inputLimit();
            add(ProfileInputs.keyBytes(value, maximumKey), 1);
        }
        void algorithm(AlgorithmKey value, long maximumKey) {
            if (value.literal() != null)
                key(value.literal(), maximumKey);
        }
        void smoothing(SmoothingSelection value, long keyBytes) {
            int count = value.strategies().size();
            add(count, NativeProfile.controls().smoothingKeyBytes());
            passes = Math.addExact(passes, count);
            for (var pass : value.strategies())
                algorithm(pass, keyBytes);
        }
        void following(NavigationSections.Following value, long keyBytes) {
            int count = value.weights().size();
            add(count, Double.BYTES);
            weights = Math.addExact(weights, count);
            value.strategy().filter(v -> !v.isEmpty()).ifPresent(v -> key(v, keyBytes));
            value.axes().ifPresent(v -> {
                v.radial().filter(k -> !k.isEmpty()).ifPresent(k -> key(k, keyBytes));
                v.tangential().filter(k -> !k.isEmpty()).ifPresent(k -> key(k, keyBytes));
                key(v.facing(), keyBytes);
            });
        }
        void common(NativeProfile.Settings value, long keyBytes) {
            algorithm(value.strategy(), keyBytes);
            value.smoothing().ifPresent(v -> smoothing(v, keyBytes));
            value.following().ifPresent(v -> following(v, keyBytes));
        }
        void overrides(NativeProfile.Overrides value, long keyBytes) {
            value.strategy().ifPresent(v -> algorithm(v, keyBytes));
            value.smoothing().ifPresent(v -> smoothing(v, keyBytes));
            value.following().ifPresent(v -> following(v, keyBytes));
        }
    }
    static Budget budget(BoundProfileBuilder builder, NativeProfile.Input input,
                         NavigationProfile.SetupLimits setup) {
        var composition = builder.composition;
        followingCaps(input.commonOverrides(), input.commonLimits());
        followingCaps(Optional.of(input.profile()), input.profileLimits());
        long maximum =
            composition == null ? setup.inputBytes() : composition.settings.maximumWireBytes();
        var payload = new Payload(maximum);
        payload.add(1, fixedInputBytes(builder));
        long commonKeys = composition != null && composition.commonLimits() != null
                              ? composition.commonLimits().maximumKeyBytes()
                              : maximum;
        long profileKeys = builder.configurationLimits == null
                               ? maximum
                               : builder.configurationLimits.maximumKeyBytes();
        payload.common(input.common(), maximum);
        input.commonOverrides().ifPresent(v -> payload.overrides(v, commonKeys));
        payload.overrides(input.profile(), profileKeys);
        input.composition().ifPresent(
            v -> payload.overrides(v, composition.settings.staging().maximumKeyBytes()));
        input.commonRepair().ifPresent(v -> payload.algorithm(v.key(), maximum));
        input.repair().ifPresent(v -> payload.algorithm(v.key(), maximum));
        var controls = NativeCatalogue.controls();
        if (builder.catalogue != null) {
            if (builder.catalogue.size() > setup.entries())
                throw ProfileInputs.inputLimit();
            payload.add(builder.catalogue.size(), NativeProfile.controls().movementInputBytes());
            payload.add(builder.catalogue.size(), controls.durationBytes());
            for (var entry : builder.catalogue)
                payload.key(entry.key(), setup.keyBytes());
        }
        if (builder.selection != null) {
            if (builder.selection.size() > setup.entries())
                throw ProfileInputs.inputLimit();
            payload.add(builder.selection.size(), controls.selectionKeyBytes());
            for (var key : builder.selection)
                payload.key(key, setup.keyBytes());
        }
        long durations = setup.entries();
        if (builder.movementSelection != null) {
            // O(1) use of the declared quota. The native resolver counts only
            // selected durations, including replacements, during its existing pass.
            // Unselected catalogue rows cannot increase the profile's cap.
            durations = builder.movementSelection.limits().maximumDurations();
            var patches = builder.movementSelection.patches();
            if (patches.size() > setup.entries())
                throw ProfileInputs.inputLimit();
            payload.add(patches.size(), controls.selectionPatchBytes());
            for (var patch : patches) {
                payload.key(patch.values().key(), setup.keyBytes());
                if (patch.values().generation().isPresent())
                    payload.add(patch.values().generation().orElseThrow().durations().size(),
                                controls.durationBytes());
            }
        }
        var capture = composition == null
                          ? new ProfileComposition.CaptureLimits(maximum, payload.passes,
                                                                 payload.weights, setup.entries(),
                                                                 durations, setup.inputBytes())
                          : composition.settings.capture();
        var staging = composition == null
                          ? new ProfileComposition.StagingLimits(
                                maximum, payload.passes, setup.inputBytes(), payload.weights)
                          : composition.settings.staging();
        long candidates = 0, followingBytes = 0;
        if (composition != null) {
            candidates = composition.settings.maximumFollowingCandidates();
            followingBytes = composition.settings.maximumFollowingBytes();
        } else if (builder.configurationLimits != null && input.profile().following().isPresent()) {
            candidates = builder.configurationLimits.maximumFollowingCandidates();
            followingBytes = builder.configurationLimits.maximumFollowingBytes();
        } else {
            var following =
                builder.orientation == null ? builder.following : builder.orientation.following();
            if (following != null) {
                candidates = following.limits().maximumCandidates();
                followingBytes = following.limits().maximumConfigurationBytes();
            }
        }
        // Publication caps retain their declared source; this does not resolve or
        // validate the profile. A whole following section may lower its own cap.
        var following =
            input.composition()
                .flatMap(NativeProfile.Overrides::following)
                .or(() -> input.profile().following())
                .or(() -> input.commonOverrides().flatMap(NativeProfile.Overrides::following))
                .or(() -> input.common().following());
        if (following.isPresent())
            followingBytes = Math.min(followingBytes, following.orElseThrow().policyBytes());
        if (input.composition().flatMap(NativeProfile.Overrides::following).isEmpty()) {
            if (input.profile().following().isPresent() && builder.configurationLimits != null)
                followingBytes =
                    Math.min(followingBytes, builder.configurationLimits.maximumFollowingBytes());
            else if (input.commonOverrides()
                         .flatMap(NativeProfile.Overrides::following)
                         .isPresent() &&
                     composition != null && composition.commonLimits() != null)
                followingBytes =
                    Math.min(followingBytes, composition.commonLimits().maximumFollowingBytes());
        }
        var resolution = new NativeProfile.ResolutionLimits(
            composition == null ? maximum : composition.settings.maximumStrategyKeyBytes(),
            setup.entries(), setup.keyBytes(), durations, setup.selectionBytes(), candidates,
            followingBytes);
        var limits = new NativeProfile.SetupLimits(
            setup.work(), NativeProfile.controls().peerBytes(),
            new NativeProfile.ConversionLimits(
                setup.inputBytes(), maximum,
                Math.addExact(capture.maximumPasses(), staging.maximumPasses()),
                Math.addExact(capture.maximumWeights(), staging.maximumFollowingWeights())),
            capture, staging, resolution, composition == null);
        return new Budget(limits, payload.bytes);
    }
}
