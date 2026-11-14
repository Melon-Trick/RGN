// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Status;

/** Public ownership/report policy shared by the two native registry roles. */
public abstract class BoundRegistry implements AutoCloseable {
    private final Thread owner = Thread.currentThread();
    private final NativeRegistries peer;
    private boolean closed;

    protected BoundRegistry(NativeRegistries peer) { this.peer = peer; }

    protected static NativeRegistries.Build createRoot(SearchRegistry.Limits limits,
                                                       SearchRegistry.DelegationLimits delegation) {
        Objects.requireNonNull(limits);
        Objects.requireNonNull(delegation);
        if (NativeRawQuery.ownerCallActive())
            return new NativeRegistries.Build(Status.REENTRANT, 0, 0, 0, 0, Optional.empty());
        var controls = NativeRegistries.controls();
        return NativeRegistries.custom(
            limits, delegation, Math.addExact(controls.peerBytes(), controls.registryBytes()));
    }
    protected static SearchRegistry.Report creation(NativeRegistries.Build value) {
        return new SearchRegistry.Report(
            value.status(), 0, 0, value.work(),
            Math.addExact(value.handleBytes(), value.registryControlBytes()), 0, 0, 0,
            Optional.empty(), value.wireBytes());
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Search registry belongs to another thread");
    }
    /** Typed owner for connected JNI consumers, never an address or another native root. */
    public final NativeRegistries nativeValue() {
        requireOwner();
        if (closed)
            throw new IllegalStateException("Search registry is closed");
        if (NativeRawQuery.ownerCallActive())
            throw new SearchException(Status.REENTRANT);
        return peer;
    }
    protected final SearchRegistry.Report report(FactoryValues.Report value) {
        return new SearchRegistry.Report(
            value.status(), value.strategies(), value.keyBytes(), value.work(),
            value.controlBytes(), value.retirementFailures(), peer.liveJavaQueries(),
            peer.javaRetirementFailures(), peer.retirementFailure(), value.wireBytes());
    }
    public final SearchRegistry.Report inspect() { return report(nativeValue().inspect()); }
    public final Optional<Throwable> retirementFailure() {
        requireOwner();
        return peer.retirementFailure();
    }
    @Override
    public final void close() {
        requireOwner();
        if (closed)
            return;
        var value = nativeValue();
        if (value.inspect().captured())
            throw new SearchException(Status.AUTHORITY_UNRESOLVED);
        value.close();
        closed = true;
    }
}
