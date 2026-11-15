// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.Objects;

import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.Utf8;
import rgn.internal.navigation.AlgorithmKey;
import rgn.motion.steering.SteeringChoice;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.support.Status;

/** Bounded setup adaptation only; no configuration or algorithm resolution. */
final class ProfileInputs {
    private ProfileInputs() {}
    static PlanningException failed(Status status) {
        return new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0), null);
    }
    static PlanningException inputLimit() { return failed(Status.MEMORY_LIMIT); }
    static long keyBytes(String key, long maximum) {
        Objects.requireNonNull(key);
        if (key.length() > maximum)
            throw failed(Status.INVALID);
        long bytes = Utf8.length(key);
        if (bytes < 0 || bytes == 0)
            throw failed(Status.INVALID);
        if (bytes > maximum || bytes > Integer.MAX_VALUE)
            throw failed(Status.INVALID);
        return bytes;
    }
    static long retainedBytes(AlgorithmKey key) {
        return key.literal() == null ? 0 : keyBytes(key.literal(), Long.MAX_VALUE);
    }
    static NativeChoice capture(SteeringChoice value) {
        return capture(value, NativeRegistry.choiceControls().peerBytes());
    }
    static NativeChoice capture(SteeringChoice value, long maximumBytes) {
        if (NativeRawQuery.ownerCallActive())
            throw failed(Status.REENTRANT);
        long bytes = NativeRegistry.choiceControls().peerBytes();
        if (bytes > maximumBytes)
            throw inputLimit();
        var built = NativeChoice.nativeValue(value).share(bytes);
        if (built.choice().isEmpty())
            throw failed(built.report().status());
        return built.choice().orElseThrow();
    }
    static NativeProfile.Domains domains(Domain[] values) {
        Objects.requireNonNull(values);
        boolean ground = false, volume = false;
        for (var value : values) {
            Objects.requireNonNull(value);
            if (value == Domain.GROUND) {
                if (ground)
                    throw new IllegalArgumentException("Duplicate Ground domain");
                ground = true;
            } else {
                if (volume)
                    throw new IllegalArgumentException("Duplicate Volume domain");
                volume = true;
            }
        }
        if (!ground && !volume)
            throw new IllegalArgumentException("Select at least one domain");
        return ground && volume ? NativeProfile.Domains.GROUND_AND_VOLUME
        : ground                ? NativeProfile.Domains.GROUND
                                : NativeProfile.Domains.VOLUME;
    }
}
