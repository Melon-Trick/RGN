// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.profile;

import java.lang.foreign.SegmentAllocator;
import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnNavigationProfileInput;
import rgn.internal.ffm.RgnNavigationRepairSettings;
import rgn.internal.ffm.RgnSessionRevisions;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.search.SearchWire;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.profile.NavigationProfile.Limits;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile.SetupLimits;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

public final class NavigationProfileWire {
    private NavigationProfileWire() {}

    public static MemorySegment settings(SegmentAllocator call, Revision profile,
                                         Revision catalogue, SearchStrategy strategy,
                                         PreparationSettings settings, Limits limits,
                                         SetupLimits setup) {
        var output = RgnNavigationProfileInput.allocate(call);
        GeometryWire.write(RgnNavigationProfileInput.profile(output), profile);
        // Internal null denotes the explicit source-managed terminal, never an empty selection.
        if (catalogue != null)
            GeometryWire.write(RgnNavigationProfileInput.catalogue(output), catalogue);
        RgnNavigationProfileInput.strategy(output, SearchWire.strategy(strategy));
        RgnNavigationProfileInput.positionError(output, settings.positionError());
        RgnNavigationProfileInput.velocityError(output, settings.velocityError());
        RgnNavigationProfileInput.timeError(output, settings.timeError());
        RgnNavigationProfileInput.maximumStep(output, settings.maximumStep());
        RgnNavigationProfileInput.searchStates(output, limits.searchStates());
        RgnNavigationProfileInput.queueEntries(output, limits.queueEntries());
        RgnNavigationProfileInput.searchBytes(output, limits.searchBytes());
        RgnNavigationProfileInput.pathBytes(output, limits.pathBytes());
        RgnNavigationProfileInput.checkBytes(output, limits.checkBytes());
        RgnNavigationProfileInput.sequencePhases(output, limits.sequencePhases());
        RgnNavigationProfileInput.sequenceScratchBytes(output, limits.sequenceScratchBytes());
        RgnNavigationProfileInput.sequenceBytes(output, limits.sequenceBytes());
        RgnNavigationProfileInput.samplingBytes(output, limits.samplingBytes());
        RgnNavigationProfileInput.work(output, setup.work());
        RgnNavigationProfileInput.inputBytes(output, setup.inputBytes());
        RgnNavigationProfileInput.movementEntries(output, setup.entries());
        RgnNavigationProfileInput.movementKeyBytes(output, setup.keyBytes());
        RgnNavigationProfileInput.catalogueBytes(output, setup.catalogueBytes());
        RgnNavigationProfileInput.selectionBytes(output, setup.selectionBytes());
        return output;
    }

    public static MemorySegment repair(SegmentAllocator call, RepairSettings repair) {
        var output = RgnNavigationRepairSettings.allocate(call);
        GeometryWire.write(RgnNavigationRepairSettings.revision(output), repair.revision());
        RgnNavigationRepairSettings.strategy(output, SearchWire.strategy(repair.strategy()));
        RgnNavigationRepairSettings.searchScratchBytes(output, repair.searchScratchBytes());
        RgnNavigationRepairSettings.changedStates(output, repair.changedStates());
        return output;
    }

    public static MemorySegment session(SegmentAllocator call, SessionRevisions revisions) {
        var output = RgnSessionRevisions.allocate(call);
        GeometryWire.write(RgnSessionRevisions.source(output), revisions.source());
        GeometryWire.write(RgnSessionRevisions.graph(output), revisions.graph());
        return output;
    }
}
