// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement.catalogue;

import rgn.internal.jni.movement.BoundModel;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.MovementModel;
import rgn.movement.MovementStatus;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.MovementRequest.Issue;
import rgn.support.Revision;
import rgn.support.Status;

/** Public catalogue composition over its sole native owner. No resolver or C25 handle. */
public final class BoundCatalogue extends NativeOwner.View implements MovementCatalogue {
    private final NativeCatalogue peer;
    private final CatalogueControls controls;
    private BoundCatalogue(NativeCatalogue peer, CatalogueControls controls) {
        super(peer);
        this.peer = peer;
        this.controls = controls;
    }
    static boolean reentrant() { return NativeRawQuery.ownerCallActive(); }
    static void checkStatus(Status status) {
        if (status != Status.READY)
            throw new CatalogueException(status);
    }
    private void checkOwner() {
        try {
            enter();
            leave();
        } catch (WrongThreadException wrong) {
            throw new CatalogueException(Status.WRONG_THREAD);
        }
    }
    public NativeCatalogue nativeValue() {
        var captured = borrowForCapture();
        if (reentrant())
            throw new CatalogueException(Status.REENTRANT);
        return captured;
    }
    /** Call-local access for a synchronous native capture. The JNI reader rechecks the peer. */
    public NativeCatalogue borrowForCapture() {
        checkOwner();
        return peer;
    }
    CatalogueControls controls() { return controls; }
    private static Report refused(Status status) {
        return new Report(status, Issue.NONE, Optional.empty(), 0);
    }
    private static NativeCatalogue.Limits limits(Limits limits, CatalogueControls controls) {
        return new NativeCatalogue.Limits(
            limits.maximumEntries(), limits.maximumKeyBytes(), limits.maximumDurations(),
            limits.maximumBytes(), limits.conversionBytes(), limits.work(), controls.peerBytes());
    }
    private static Build bind(NativeCatalogue.Build build, CatalogueControls controls) {
        boolean published = false;
        try {
            var result =
                new Build(build.report(),
                          build.catalogue().map(
                              peer -> (MovementCatalogue) new BoundCatalogue(peer, controls)));
            published = true;
            return result;
        } finally {
            if (!published)
                build.catalogue().ifPresent(NativeCatalogue::close);
        }
    }
    public static Build create(Revision revision, List<Entry> entries, Limits limits) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(entries);
        Objects.requireNonNull(limits);
        if (reentrant())
            return new Build(refused(Status.REENTRANT), Optional.empty());
        var controls = NativeCatalogue.controls();
        return bind(NativeCatalogue.createProjected(revision, entries, limits(limits, controls),
                                                    limits.maximumWireBytes()),
                    controls);
    }
    @Override
    public Build derive(Revision revision, List<Entry> added, List<Entry> replaced, Limits limits) {
        checkOwner();
        Objects.requireNonNull(limits);
        if (reentrant())
            return new Build(refused(Status.REENTRANT), Optional.empty());
        return bind(peer.deriveProjected(revision, added, replaced, limits(limits, controls),
                                         limits.maximumWireBytes()),
                    controls);
    }
    @Override
    public MovementCatalogue share(long maximumWireBytes) {
        checkOwner();
        if (reentrant())
            throw new CatalogueException(Status.REENTRANT);
        var shared = peer.shareProjected(controls.peerBytes(), maximumWireBytes);
        checkStatus(shared.report().status());
        return bind(shared, controls).catalogue().orElseThrow();
    }
    @Override
    public Report inspect(long maximumWireBytes) {
        checkOwner();
        if (reentrant())
            return refused(Status.REENTRANT);
        return peer.inspectProjected(maximumWireBytes);
    }
    @Override
    public Read entry(long index, InspectionLimits limits) {
        checkOwner();
        Objects.requireNonNull(limits);
        return reentrant() ? new Read(Status.REENTRANT, Optional.empty(), 0)
                           : peer.entry(index, limits);
    }
    @Override
    public Read find(String key, InspectionLimits limits) {
        checkOwner();
        Objects.requireNonNull(key);
        Objects.requireNonNull(limits);
        return reentrant() ? new Read(Status.REENTRANT, Optional.empty(), 0)
                           : peer.find(key, limits);
    }
    @Override
    public MovementModel.Build model(String key, MovementModel.CaptureLimits limits) {
        checkOwner();
        Objects.requireNonNull(key);
        Objects.requireNonNull(limits);
        if (reentrant())
            return new MovementModel.Build(
                Status.REENTRANT,
                new MovementModel.Info(new Revision(0, 0), MovementStatus.UNAVAILABLE, 0, 0, 0, 0),
                Optional.empty());
        return BoundModel.adopt(peer.model(key, limits));
    }
    @Override
    public Selection select(List<String> keys, List<Patch> patches, SelectionLimits limits) {
        return BoundSelection.create(this, keys, patches, limits);
    }
    @Override
    public void close() {
        try {
            peer.close();
        } catch (WrongThreadException wrong) {
            throw new CatalogueException(Status.WRONG_THREAD);
        } catch (IllegalStateException error) {
            if (reentrant())
                throw new CatalogueException(Status.REENTRANT);
            throw error;
        }
    }
}
