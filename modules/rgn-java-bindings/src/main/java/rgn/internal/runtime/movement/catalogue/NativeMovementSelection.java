// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.movement.catalogue;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnMovementCatalogueUse;
import rgn.internal.ffm.RgnMovementProfileOverride;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.movement.MovementCatalogueWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.catalogue.MovementCatalogue.Selection;
import rgn.movement.catalogue.MovementCatalogue.SelectionLimits;
import rgn.movement.catalogue.MovementCatalogue.CatalogueException;
import rgn.navigation.NavigationPlan.PlanningException;

/** Immutable setup values plus an independent native directory share; not a resolver. */
public final class NativeMovementSelection implements Selection {
    private final MovementCatalogue catalogue;
    private final List<String> keys;
    private final List<Patch> patches;
    private final SelectionLimits limits;
    private NativeMovementSelection(MovementCatalogue catalogue, List<String> keys,
                                    List<Patch> patches, SelectionLimits limits) {
        this.catalogue = catalogue;
        this.keys = keys;
        this.patches = patches;
        this.limits = limits;
    }
    static Selection create(MovementCatalogue source, List<String> inputKeys,
                            List<Patch> inputPatches, SelectionLimits limits) {
        Objects.requireNonNull(limits);
        var share = source.share(limits.maximumWireBytes());
        boolean retained = false;
        try (var access = NativeMovementCatalogue.borrow(share); var arena = Arena.ofConfined()) {
            // K keys and P patches require at least these fixed records. O(1)
            // check before O(K+P) reference copies; variable payloads follow.
            long minimumBytes = RgnMovementCatalogueUse.sizeof() +
                                (long)inputKeys.size() * RgnSteeringKey.sizeof() +
                                (long)inputPatches.size() * RgnMovementProfileOverride.sizeof();
            if (minimumBytes > limits.maximumWireBytes())
                throw BindingFailures.inputLimit();
            var keys = NativeMovementCatalogue.capture(inputKeys, limits.maximumEntries());
            var patches = NativeMovementCatalogue.capture(inputPatches, limits.maximumEntries());
            var wire = new SteeringWire(arena, limits.maximumWireBytes(), limits.maximumKeyBytes());
            var output = RgnSteeringKey.allocateArray(keys.size(), wire);
            for (int index = 0; index < keys.size(); ++index)
                MovementCatalogueWire.key(wire, RgnSteeringKey.asSlice(output, index),
                                          keys.get(index), limits.maximumKeyBytes());
            MovementCatalogueWire.use(wire, access.handle(), patches, limits.maximumDurations());
            var result = new NativeMovementSelection(share, keys, patches, limits);
            retained = true;
            return result;
        } catch (SteeringWire.Failure error) {
            throw new CatalogueException(error.status);
        } catch (PlanningException error) {
            throw new CatalogueException(error.report().status());
        } finally {
            if (!retained)
                share.close();
        }
    }
    public static NativeMovementSelection copy(Selection source) {
        if (!(Objects.requireNonNull(source) instanceof NativeMovementSelection value))
            throw new IllegalArgumentException("RGN-created movement selection required");
        var share = value.catalogue.share(value.limits.maximumWireBytes());
        try {
            return new NativeMovementSelection(share, value.keys, value.patches, value.limits);
        } catch (RuntimeException | Error error) {
            share.close();
            throw error;
        }
    }
    public NativeMovementCatalogue.Borrow borrow() {
        return NativeMovementCatalogue.borrow(catalogue);
    }
    private void requireOpen() {
        try (var ignored = borrow()) {
        }
    }
    @Override
    public List<String> keys() {
        requireOpen();
        return keys;
    }
    @Override
    public List<Patch> patches() {
        requireOpen();
        return patches;
    }
    @Override
    public SelectionLimits limits() {
        requireOpen();
        return limits;
    }
    public MemorySegment write(SteeringWire wire, NativeMovementCatalogue.Borrow access) {
        return MovementCatalogueWire.use(wire, access.handle(), patches, limits.maximumDurations());
    }
    @Override
    public void close() {
        catalogue.close();
    }
}
