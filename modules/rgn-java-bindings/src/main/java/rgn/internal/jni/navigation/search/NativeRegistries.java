// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.SearchRegistry;
import rgn.support.Status;

/** Actual C++ registries: integrated, or confined mutable static extensions.
 * Public facade migration remains open.
 * Builtin map/string and shared_ptr allocations are separate from the peer/control counts. */
public final class NativeRegistries extends NativeOwner {
    public record Build(Status status, long handleBytes, long registryControlBytes, long work,
                        long wireBytes, Optional<NativeRegistries> registries) {}
    private final FactoryLifecycle lifecycle;
    public static FactoryValues.Controls controls() { return FactoryNative.controls(); }
    private NativeRegistries(long handle) {
        super(handle);
        lifecycle = null;
    }
    private NativeRegistries(long handle, FactoryLifecycle lifecycle) {
        super(handle);
        this.lifecycle = lifecycle;
    }
    public static Build integrated(long maximumHandleBytes) {
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative registry handle limit");
        return integratedValue(maximumHandleBytes);
    }
    public static Build custom(SearchRegistry.Limits limits,
                               SearchRegistry.DelegationLimits delegation,
                               long maximumHandleBytes) {
        Objects.requireNonNull(limits);
        Objects.requireNonNull(delegation);
        if (maximumHandleBytes < 0)
            throw new IllegalArgumentException("Negative handle limit");
        return FactoryNative.create(limits, delegation,
                                    new FactoryLifecycle(limits.maximumLiveQueries()),
                                    maximumHandleBytes);
    }
    public FactoryValues.Report add(String key, SearchAlgorithm algorithm) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(algorithm);
        long handle = enter();
        try {
            return FactoryNative.add(handle, key, algorithm);
        } finally {
            leave();
        }
    }
    public FactoryValues.Report addIncremental(String key, IncrementalAlgorithm algorithm,
                                               IncrementalAlgorithm.Capabilities capabilities) {
        Objects.requireNonNull(key);
        Objects.requireNonNull(algorithm);
        Objects.requireNonNull(capabilities);
        long handle = enter();
        try {
            return IncrementalNative.add(handle, key, algorithm, capabilities);
        } finally {
            leave();
        }
    }
    public FactoryValues.Report inspect() {
        long handle = enter();
        try {
            return FactoryNative.inspect(handle);
        } finally {
            leave();
        }
    }
    public int liveJavaQueries() { return lifecycle == null ? 0 : lifecycle.live(); }
    public long javaRetirementFailures() { return lifecycle == null ? 0 : lifecycle.failures(); }
    public Optional<Throwable> retirementFailure() {
        return lifecycle == null ? Optional.empty() : Optional.ofNullable(lifecycle.failure());
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build integratedValue(long maximumHandleBytes);
    private static native void destroyValue(long handle);
}
