// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.configuration;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationConfigurationInfo;
import rgn.internal.ffm.RgnNavigationRequest;
import rgn.internal.ffm.RgnNavigationRequestReport;
import rgn.internal.ffm.RgnNavigationResolutionLimits;
import rgn.internal.transport.GeometryWire;
import rgn.navigation.configuration.NavigationRequest.Configuration;
import rgn.navigation.configuration.NavigationRequest.Origin;
import rgn.navigation.configuration.NavigationRequest.Report;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.configuration.NavigationRequest;

public final class NavigationRequestWire {
    private NavigationRequestWire() {}
    public static MemorySegment request(Arena call, NavigationRequest request) {
        var output = RgnNavigationRequest.allocate(call);
        GeometryWire.write(RgnNavigationRequest.revision(output), request.revision());
        request.repairRevision().ifPresent(
            value -> GeometryWire.write(RgnNavigationRequest.repairRevision(output), value));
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
    public static MemorySegment limits(Arena call, NavigationRequest.Limits limits) {
        var output = RgnNavigationResolutionLimits.allocate(call);
        RgnNavigationResolutionLimits.work(output, limits.work());
        RgnNavigationResolutionLimits.maximumStrategyKeyBytes(output, limits.strategyKeyBytes());
        RgnNavigationResolutionLimits.movementEntries(output, limits.movements());
        RgnNavigationResolutionLimits.movementKeyBytes(output, limits.movementKeyBytes());
        RgnNavigationResolutionLimits.movementDurations(output, limits.durations());
        RgnNavigationResolutionLimits.followingCandidates(output, limits.followingCandidates());
        return output;
    }
    public static Report report(MemorySegment report) {
        return new Report(RgnNavigationRequestReport.work(report),
            configuration(RgnNavigationRequestReport.configuration(report)),
            RgnNavigationRequestReport.hasRepair(report) != 0
                ? Optional.of(configuration(RgnNavigationRequestReport.repair(report)))
                : Optional.empty());
    }
    private static Configuration configuration(MemorySegment value) {
        return new Configuration(
            GeometryWire.revision(RgnNavigationConfigurationInfo.effective(value)),
            GeometryWire.revision(RgnNavigationConfigurationInfo.common(value)),
            RgnNavigationConfigurationInfo.hasProfile(value) != 0
                ? Optional.of(GeometryWire.revision(RgnNavigationConfigurationInfo.profile(value)))
                : Optional.empty(),
            RgnNavigationConfigurationInfo.hasRequest(value) != 0
                ? Optional.of(GeometryWire.revision(RgnNavigationConfigurationInfo.request(value)))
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
    public static Origin origin(int wire) {
        if (wire == RgnNative.rgnOriginCommon())
            return Origin.COMMON;
        if (wire == RgnNative.rgnOriginProfile())
            return Origin.PROFILE;
        if (wire == RgnNative.rgnOriginRequest())
            return Origin.REQUEST;
        throw new LinkageError("Unknown native configuration origin: " + wire);
    }
}
