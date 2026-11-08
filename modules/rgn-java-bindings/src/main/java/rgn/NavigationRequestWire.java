// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.NavigationRequest.Configuration;
import rgn.NavigationRequest.Origin;
import rgn.NavigationRequest.Report;
import rgn.NavigationRequest.Search;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationConfigurationInfo;
import rgn.internal.ffm.RgnNavigationRequest;
import rgn.internal.ffm.RgnNavigationRequestReport;
import rgn.internal.ffm.RgnNavigationResolutionLimits;

final class NavigationRequestWire {
    private NavigationRequestWire() {}
    static MemorySegment request(Arena call, NavigationRequest request) {
        var output = RgnNavigationRequest.allocate(call);
        GroundWire.write(RgnNavigationRequest.revision(output), request.revision());
        request.repairRevision().ifPresent(
            value -> GroundWire.write(RgnNavigationRequest.repairRevision(output), value));
        int sections = 0;
        if (request.search().isPresent()) {
            var search = request.search().orElseThrow();
            sections |= RgnNative.rgnProfileRequestSearch();
            RgnNavigationRequest.searchStates(output, search.states());
            RgnNavigationRequest.queueEntries(output, search.queueEntries());
            RgnNavigationRequest.searchBytes(output, search.bytes());
        }
        if (request.pathBytes().isPresent()) {
            sections |= RgnNative.rgnProfileRequestPath();
            RgnNavigationRequest.pathBytes(output, request.pathBytes().getAsLong());
        }
        RgnNavigationRequest.sections(output, sections);
        return output;
    }
    static MemorySegment limits(Arena call, NavigationRequest.Limits limits) {
        var output = RgnNavigationResolutionLimits.allocate(call);
        RgnNavigationResolutionLimits.work(output, limits.work());
        RgnNavigationResolutionLimits.maximumStrategyKeyBytes(output, limits.strategyKeyBytes());
        RgnNavigationResolutionLimits.movementEntries(output, limits.movements());
        RgnNavigationResolutionLimits.movementKeyBytes(output, limits.movementKeyBytes());
        RgnNavigationResolutionLimits.movementDurations(output, limits.durations());
        RgnNavigationResolutionLimits.followingCandidates(output, limits.followingCandidates());
        return output;
    }
    static Report report(MemorySegment report) {
        return new Report(
            RgnNavigationRequestReport.work(report),
            configuration(RgnNavigationRequestReport.configuration(report)),
            RgnNavigationRequestReport.hasRepair(report) != 0
                ? Optional.of(configuration(RgnNavigationRequestReport.repair(report)))
                : Optional.empty());
    }
    private static Configuration configuration(MemorySegment value) {
        return new Configuration(
            GroundWire.revision(RgnNavigationConfigurationInfo.effective(value)),
            GroundWire.revision(RgnNavigationConfigurationInfo.common(value)),
            RgnNavigationConfigurationInfo.hasProfile(value) != 0
                ? Optional.of(GroundWire.revision(RgnNavigationConfigurationInfo.profile(value)))
                : Optional.empty(),
            RgnNavigationConfigurationInfo.hasRequest(value) != 0
                ? Optional.of(GroundWire.revision(RgnNavigationConfigurationInfo.request(value)))
                : Optional.empty(),
            origin(RgnNavigationConfigurationInfo.searchOrigin(value)),
            origin(RgnNavigationConfigurationInfo.pathOrigin(value)),
            new Search(RgnNavigationConfigurationInfo.searchStates(value),
                       RgnNavigationConfigurationInfo.queueEntries(value),
                       RgnNavigationConfigurationInfo.searchBytes(value)),
            RgnNavigationConfigurationInfo.pathBytes(value),
            RgnNavigationConfigurationInfo.sharedEntries(value),
            RgnNavigationConfigurationInfo.sharedMovementTable(value) != 0,
            RgnNavigationConfigurationInfo.sharedFollowingTable(value) != 0);
    }
    private static Origin origin(int wire) {
        if (wire == RgnNative.rgnOriginCommon())
            return Origin.COMMON;
        if (wire == RgnNative.rgnOriginProfile())
            return Origin.PROFILE;
        if (wire == RgnNative.rgnOriginRequest())
            return Origin.REQUEST;
        throw new LinkageError("Unknown native configuration origin: " + wire);
    }
}
