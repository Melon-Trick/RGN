// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.smoothing;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.support.Status;

/** Complete public registry contract over its one native owner, without copied callbacks. */
public final class BoundSmoothingRegistry implements SmoothingRegistry {
    private final NativeSmoothingRegistry peer;

    private BoundSmoothingRegistry(NativeSmoothingRegistry peer) { this.peer = peer; }

    public static Build create(Limits limits) {
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            return new Build(new Report(Status.REENTRANT, 0, 0, 0, 0, 0), Optional.empty());
        // One fixed native control, sized by C++, not a retry with a larger grant.
        // O(1) adapter state; native registry/setup and host/VM storage are separate.
        var built = NativeSmoothingRegistry.create(limits, NativeSmoothingRegistry.controlBytes());
        boolean published = false;
        try {
            var result =
                new Build(report(built.report()),
                          built.registry().map(
                              value -> (SmoothingRegistry) new BoundSmoothingRegistry(value)));
            published = true;
            return result;
        } finally {
            if (!published)
                built.registry().ifPresent(NativeSmoothingRegistry::close);
        }
    }

    private static Report report(NativeSmoothingRegistry.Report value) {
        // No C25 wire is allocated. This reports actual per-call JNI conversion
        // payload high-water, excluding fixed controls, VM and allocator metadata.
        return new Report(value.status(), value.strategies(), value.keyBytes(),
                          value.logicalBytes(), value.work(), value.conversionBytes());
    }

    private static void reentrant() {
        if (NativeRawQuery.ownerCallActive())
            throw new RegistryException(Status.REENTRANT);
    }

    /** Borrow the actual owner for a connected consumer. Native entry rechecks it. */
    public static NativeSmoothingRegistry nativeValue(SmoothingRegistry registry) {
        if (!(Objects.requireNonNull(registry) instanceof BoundSmoothingRegistry value))
            throw new IllegalArgumentException("An RGN JNI smoothing registry is required");
        try {
            value.peer.checkOpen();
        } catch (WrongThreadException error) {
            throw new RegistryException(Status.WRONG_THREAD);
        }
        reentrant();
        return value.peer;
    }

    @Override
    public Report add(String key, SmoothingPass.Strategy strategy) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(strategy);
        return report(nativeValue(this).add(key, strategy));
    }

    @Override
    public Report inspect() {
        return report(nativeValue(this).inspect());
    }

    @Override
    public void close() {
        reentrant();
        try {
            peer.close();
        } catch (WrongThreadException error) {
            throw new RegistryException(Status.WRONG_THREAD);
        }
    }
}
