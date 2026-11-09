// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.GroundSequenceRequest.Settings;
import rgn.NavigationProfile.Limits;
import rgn.NavigationProfile.RepairSettings;
import rgn.NavigationProfile.SessionRevisions;
import rgn.NavigationProfile.SetupLimits;
import rgn.VolumeRequest.Attempt;
import rgn.internal.ffm.RgnNavigationProfileInput;
import rgn.internal.ffm.RgnNavigationRepairSettings;
import rgn.internal.ffm.RgnSessionRevisions;
import rgn.internal.ffm.RgnVolumeProfileRequest;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;

final class NavigationProfileWire {
    private NavigationProfileWire() {}

    static MemorySegment settings(Arena call, Revision profile, Revision catalogue,
        SearchStrategy strategy, Settings settings, Limits limits, SetupLimits setup) {
        var output = RgnNavigationProfileInput.allocate(call);
        GroundWire.write(RgnNavigationProfileInput.profile(output), profile);
        GroundWire.write(RgnNavigationProfileInput.catalogue(output), catalogue);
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

    static MemorySegment repair(Arena call, RepairSettings repair) {
        var output = RgnNavigationRepairSettings.allocate(call);
        GroundWire.write(RgnNavigationRepairSettings.revision(output), repair.revision());
        RgnNavigationRepairSettings.strategy(output, SearchWire.strategy(repair.strategy()));
        RgnNavigationRepairSettings.searchScratchBytes(output, repair.searchScratchBytes());
        RgnNavigationRepairSettings.changedStates(output, repair.changedStates());
        return output;
    }

    static MemorySegment session(Arena call, SessionRevisions revisions) {
        var output = RgnSessionRevisions.allocate(call);
        GroundWire.write(RgnSessionRevisions.source(output), revisions.source());
        GroundWire.write(RgnSessionRevisions.graph(output), revisions.graph());
        return output;
    }

    static MemorySegment volume(Arena call, Attempt attempt) {
        var output = RgnVolumeProfileRequest.allocate(call);
        var domain = attempt.domain();
        var limits = attempt.limits();
        GroundWire.write(RgnVolumeProfileRequest.world(output), attempt.world());
        GroundWire.write(RgnVolumeProfileRequest.request(output), attempt.request());
        GroundWire.write(RgnVolumeProfileRequest.origin(output), domain.origin());
        GroundWire.write(RgnVolumeProfileRequest.gravity(output), attempt.gravity());
        GroundWire.write(RgnVolumeProfileRequest.localBounds(output), domain.localBounds());
        GroundWire.write(RgnVolumeProfileRequest.initial(output), attempt.start());
        GroundWire.write(RgnVolumeProfileRequest.terminal(output), attempt.goal());
        RgnVolumeProfileRequest.body(output, attempt.body());
        RgnVolumeProfileRequest.maximumDepth(output, domain.maximumDepth());
        RgnVolumeProfileRequest.work(output, limits.work());
        RgnVolumeProfileRequest.inputBytes(output, limits.inputBytes());
        RgnVolumeProfileRequest.volumeTemporaryBytes(output, limits.volumeTemporaryBytes());
        RgnVolumeProfileRequest.volumeRetainedBytes(output, limits.volumeRetainedBytes());
        RgnVolumeProfileRequest.volumeCells(output, limits.volumeCells());
        RgnVolumeProfileRequest.sourceBytes(output, limits.sourceBytes());
        RgnVolumeProfileRequest.sourceScratchBytes(output, limits.sourceScratchBytes());
        RgnVolumeProfileRequest.proposalsPerState(output, limits.proposalsPerState());
        return output;
    }
}
