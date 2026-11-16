// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.smoothing;

import java.util.Objects;
import java.util.function.Function;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.support.Status;

/** Complete public registry contract over its one native owner, without copied callbacks. */
public final class BoundSmoothingRegistry implements SmoothingRegistry {
    private final NativeSmoothingRegistry peer;
    private boolean inUse;

    private BoundSmoothingRegistry(NativeSmoothingRegistry peer) { this.peer = peer; }

    public static Build create(Limits limits) {
        Objects.requireNonNull(limits);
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
        return new Report(value.status(), value.strategies(), value.keyBytes(),
                          value.logicalBytes(), value.work(), value.wireBytes());
    }

    private static void reentrant() {
        if (NativeRawQuery.ownerCallActive())
            throw new RegistryException(Status.REENTRANT);
    }

    private static BoundSmoothingRegistry checked(SmoothingRegistry registry) {
        if (!(Objects.requireNonNull(registry) instanceof BoundSmoothingRegistry value))
            throw new IllegalArgumentException("An RGN JNI smoothing registry is required");
        try {
            value.peer.checkOpen();
        } catch (WrongThreadException error) {
            throw new RegistryException(Status.WRONG_THREAD);
        }
        if (value.inUse)
            throw new RegistryException(Status.REENTRANT);
        return value;
    }

    /** One confined loan for the whole native smoothing transaction. */
    public static <T> T withRegistry(SmoothingRegistry registry,
                                     Function<NativeSmoothingRegistry, T> operation) {
        var owner = checked(registry);
        reentrant();
        owner.inUse = true;
        try {
            return operation.apply(owner.peer);
        } finally {
            owner.inUse = false;
        }
    }

    @Override
    public Report add(String key, SmoothingPass.Strategy strategy) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(strategy);
        return report(checked(this).peer.add(key, strategy));
    }

    @Override
    public Report inspect() {
        return report(checked(this).peer.inspect());
    }

    @Override
    public void close() {
        try {
            peer.close();
        } catch (WrongThreadException error) {
            throw new RegistryException(Status.WRONG_THREAD);
        }
    }
}
