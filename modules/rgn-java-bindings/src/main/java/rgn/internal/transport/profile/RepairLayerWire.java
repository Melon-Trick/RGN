// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.profile;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationRepairLayers;
import rgn.internal.ffm.RgnNavigationRepairSelection;
import rgn.internal.ffm.RgnNavigationRepairProvenance;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.configuration.NavigationRequestWire;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.transport.search.AlgorithmKeyWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.steering.Steering.Issue;
import rgn.navigation.profile.NavigationProfile.RepairChoice;
import rgn.support.Revision;
import rgn.support.Status;

/** Only data conversion; native setup validates both layers and chooses the winner. */
public final class RepairLayerWire {
    private RepairLayerWire() {}
    public record Selection(AlgorithmKey key, long scratch, long changed, Revision revision) {}
    public static MemorySegment selection(SteeringWire wire, Selection input) {
        if (input == null)
            return MemorySegment.NULL;
        var output = RgnNavigationRepairSelection.allocate(wire);
        AlgorithmKeyWire.write(input.key(), RgnNavigationRepairSelection.strategy(output), wire);
        GeometryWire.write(RgnNavigationRepairSelection.revision(output), input.revision());
        RgnNavigationRepairSelection.maximumScratchBytes(output, input.scratch());
        RgnNavigationRepairSelection.maximumChangedStates(output, input.changed());
        return output;
    }
    public static MemorySegment layers(SteeringWire wire, Selection common, Selection profile,
                                       long keyBytes) {
        if (common == null && profile == null)
            return MemorySegment.NULL;
        // Two roles, K key units: O(K) conversion and O(UTF-8(K)) wire memory,
        // charged by the caller's aggregate writer. No precedence or cap growth.
        var output = RgnNavigationRepairLayers.allocate(wire);
        RgnNavigationRepairLayers.common(output, selection(wire, common));
        RgnNavigationRepairLayers.profile(output, selection(wire, profile));
        RgnNavigationRepairLayers.maximumKeyBytes(output, keyBytes);
        return output;
    }
    public static Optional<RepairChoice> choice(MemorySegment profile, Arena arena) {
        var output = RgnNavigationRepairProvenance.allocate(arena);
        var status =
            NativeStatus.decode(RgnNative.rgnNavigationProfileInspectRepairChoice(profile, output));
        if (status == Status.UNSUPPORTED)
            return Optional.empty();
        if (status != Status.READY)
            throw new SteeringWire.Failure(status, Issue.NONE);
        return Optional.of(new RepairChoice(
            NavigationRequestWire.origin(RgnNavigationRepairProvenance.origin(output)),
            GeometryWire.revision(RgnNavigationRepairProvenance.revision(output))));
    }
}
