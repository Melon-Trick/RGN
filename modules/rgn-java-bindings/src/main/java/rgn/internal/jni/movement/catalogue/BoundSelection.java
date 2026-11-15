// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement.catalogue;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import rgn.internal.jni.support.NativeOwner;
import rgn.movement.catalogue.MovementCatalogue.CatalogueException;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.catalogue.MovementCatalogue.Selection;
import rgn.movement.catalogue.MovementCatalogue.SelectionLimits;
import rgn.support.Status;
import rgn.support.Revision;

/** Immutable bounded setup inputs plus one native catalogue share, never a profile resolver. */
public final class BoundSelection extends NativeOwner.View implements Selection {
    private final NativeCatalogue catalogue;
    private final List<String> keys;
    private final List<Patch> patches;
    private final SelectionLimits limits;
    private BoundSelection(NativeCatalogue catalogue, List<String> keys, List<Patch> patches,
                           SelectionLimits limits) {
        super(catalogue);
        this.catalogue = catalogue;
        this.keys = keys;
        this.patches = patches;
        this.limits = limits;
    }
    private void checkOwner() {
        try {
            enter();
            leave();
        } catch (WrongThreadException wrong) {
            throw new CatalogueException(Status.WRONG_THREAD);
        }
        if (BoundCatalogue.reentrant())
            throw new CatalogueException(Status.REENTRANT);
    }
    public static BoundSelection copy(Selection selected) {
        if (!(Objects.requireNonNull(selected) instanceof BoundSelection source))
            throw new IllegalArgumentException("An RGN JNI movement selection is required");
        source.checkOwner();
        var shared = source.catalogue.share(NativeCatalogue.controls().peerBytes());
        BoundCatalogue.checkStatus(shared.report().status());
        boolean published = false;
        try {
            var result = new BoundSelection(shared.catalogue().orElseThrow(), source.keys,
                                            source.patches, source.limits);
            published = true;
            return result;
        } finally {
            if (!published)
                shared.catalogue().ifPresent(NativeCatalogue::close);
        }
    }
    public Revision catalogueRevision() {
        checkOwner();
        var report = catalogue.inspectProjected(NativeCatalogue.controls().reportBytes());
        BoundCatalogue.checkStatus(report.status());
        return report.statistics().orElseThrow().revision();
    }
    private static <T> List<T> copy(List<T> source, int count) {
        // N references: O(N) time and retained slots, after fixed-byte/count
        // admission. No input.toArray or Java UTF-8/physics/selection resolver.
        // Host getters and JVM metadata are separate. Source must remain stable.
        var result = new ArrayList<T>(count);
        for (int index = 0; index < count; ++index)
            result.add(Objects.requireNonNull(source.get(index)));
        if (source.size() != count)
            throw new CatalogueException(Status.INVALID);
        return List.copyOf(result);
    }
    static Selection create(BoundCatalogue source, List<String> keys, List<Patch> patches,
                            SelectionLimits limits) {
        Objects.requireNonNull(keys);
        Objects.requireNonNull(patches);
        Objects.requireNonNull(limits);
        var owner = source.nativeValue();
        var controls = source.controls();
        if (limits.maximumWireBytes() < controls.selectionBytes())
            throw new CatalogueException(Status.MEMORY_LIMIT);
        // One bounded native peer retains the immutable directory in O(1) time
        // and storage. Only selection inputs consume this caller's wire budget;
        // a public catalogue share report is not part of that projection.
        var shared = owner.share(controls.peerBytes());
        BoundCatalogue.checkStatus(shared.report().status());
        var catalogue = shared.catalogue().orElseThrow();
        boolean published = false;
        try {
            int keyCount = keys.size(), patchCount = patches.size();
            if (keyCount < 0 || patchCount < 0)
                throw new CatalogueException(Status.INVALID);
            if (keyCount > limits.maximumEntries() || patchCount > limits.maximumEntries())
                throw new CatalogueException(Status.MEMORY_LIMIT);
            long fixed;
            try {
                fixed = Math.addExact(
                    controls.selectionBytes(),
                    Math.addExact(
                        Math.multiplyExact((long)keyCount, controls.selectionKeyBytes()),
                        Math.multiplyExact((long)patchCount, controls.selectionPatchBytes())));
            } catch (ArithmeticException overflow) {
                throw new CatalogueException(Status.MEMORY_LIMIT);
            }
            if (fixed > limits.maximumWireBytes())
                throw new CatalogueException(Status.MEMORY_LIMIT);
            var copiedKeys = copy(keys, keyCount);
            var copiedPatches = copy(patches, patchCount);
            BoundCatalogue.checkStatus(
                NativeSelection.validateSetup(copiedKeys, copiedPatches, limits));
            var result = new BoundSelection(catalogue, copiedKeys, copiedPatches, limits);
            published = true;
            return result;
        } finally {
            if (!published)
                catalogue.close();
        }
    }
    /** Explicit resolver budgets belong to the caller. Debit reported work before
     * using the remainder for profile construction; this method never renews it. */
    public NativeSelection.Build capture(NativeSelection.Limits limits) {
        checkOwner();
        return catalogue.select(keys, patches, Objects.requireNonNull(limits));
    }
    @Override
    public List<String> keys() {
        checkOwner();
        return keys;
    }
    @Override
    public List<Patch> patches() {
        checkOwner();
        return patches;
    }
    @Override
    public SelectionLimits limits() {
        checkOwner();
        return limits;
    }
    @Override
    public void close() {
        try {
            catalogue.close();
        } catch (WrongThreadException wrong) {
            throw new CatalogueException(Status.WRONG_THREAD);
        } catch (IllegalStateException error) {
            if (BoundCatalogue.reentrant())
                throw new CatalogueException(Status.REENTRANT);
            throw error;
        }
    }
}
