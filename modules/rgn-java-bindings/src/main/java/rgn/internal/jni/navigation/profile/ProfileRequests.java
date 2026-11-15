// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest;
import rgn.support.Status;

/** Public request adaptation only. Resolution, permissions, tables and provenance stay native. */
final class ProfileRequests {
    private ProfileRequests() {}
    static NativeProfile.NavigationBuild resolve(NativeProfile root, NavigationRequest request,
                                                 NavigationRequest.Limits limits) {
        Objects.requireNonNull(root);
        Objects.requireNonNull(request);
        Objects.requireNonNull(limits);
        if (NativeRawQuery.ownerCallActive())
            throw new PlanningException(new NavigationPlan.Report(Status.REENTRANT, 0, 0, 0, 0),
                                        null);
        try {
            var overrides = new NativeProfile.Overrides(
                Optional.empty(), request.search(), Optional.empty(), Optional.empty(),
                Optional.empty(), request.pathBytes(), Optional.empty(), Optional.empty(),
                Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
                Optional.empty());
            var input = new NativeProfile.Request(
                overrides, request.revision(),
                request.repairRevision().map(
                    v -> new NativeProfile.RepairRequest(v, Optional.empty())),
                Optional.empty(), false);
            // Fixed scalar overrides: O(1) Java/native conversion, no key/array
            // backing and no new movement/following table permitted. Resolution
            // still checks inherited cardinalities under the caller's one grant.
            // VM/fixed controls and resolver work are separate; no budget retry.
            var nativeLimits = new NativeProfile.RequestLimits(
                limits.work(), NativeProfile.controls().peerBytes(),
                new NativeProfile.ConversionLimits(0, 0, 0, 0),
                new NativeProfile.ResolutionLimits(limits.strategyKeyBytes(), limits.movements(),
                                                   limits.movementKeyBytes(), limits.durations(), 0,
                                                   limits.followingCandidates(), 0));
            var built = root.request(input, nativeLimits);
            boolean published = false;
            try {
                Optional<NavigationRequest.Report> report = Optional.empty();
                if (built.profile().isPresent()) {
                    var child = built.profile().orElseThrow();
                    var actual = child.navigationConfiguration(false).orElseThrow(
                        () -> new LinkageError("Missing resolved navigation configuration"));
                    report = Optional.of(
                        new NavigationRequest.Report(built.report().statistics().work(), actual,
                                                     child.navigationConfiguration(true)));
                }
                var result =
                    new NativeProfile.NavigationBuild(built.report(), built.profile(), report);
                published = true;
                return result;
            } finally {
                if (!published)
                    built.profile().ifPresent(NativeProfile::close);
            }
        } catch (WrongThreadException failure) {
            throw new PlanningException(new NavigationPlan.Report(Status.WRONG_THREAD, 0, 0, 0, 0),
                                        failure);
        }
    }
}
