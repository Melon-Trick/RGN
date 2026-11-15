// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.profile;

import java.util.Objects;
import java.util.Optional;
import java.util.function.Function;
import java.util.function.Supplier;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.profile.ProfileComposition;
import rgn.support.Status;

/** Public request adaptation only. Resolution, permissions, tables and provenance stay native. */
final class ProfileRequests {
    private ProfileRequests() {}
    private static <T> T call(Supplier<T> operation) {
        if (NativeRawQuery.ownerCallActive())
            throw new PlanningException(new NavigationPlan.Report(Status.REENTRANT, 0, 0, 0, 0),
                                        null);
        try {
            return operation.get();
        } catch (WrongThreadException failure) {
            throw new PlanningException(new NavigationPlan.Report(Status.WRONG_THREAD, 0, 0, 0, 0),
                                        failure);
        }
    }
    private static NativeProfile.Request input(NavigationRequest request,
                                               Optional<MovementRequest> movements) {
        var overrides = new NativeProfile.Overrides(
            Optional.empty(), request.search(), Optional.empty(), Optional.empty(),
            Optional.empty(), request.pathBytes(), Optional.empty(), Optional.empty(),
            Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
            Optional.empty());
        return new NativeProfile.Request(
            overrides, request.revision(),
            request.repairRevision().map(v -> new NativeProfile.RepairRequest(v, Optional.empty())),
            Optional.empty(), false, movements);
    }
    private static NativeProfile.ResolutionLimits resolution(NavigationRequest.Limits limits,
                                                             long movementBytes) {
        return new NativeProfile.ResolutionLimits(limits.strategyKeyBytes(), limits.movements(),
                                                  limits.movementKeyBytes(), limits.durations(),
                                                  movementBytes, limits.followingCandidates(), 0);
    }
    private static <T> T publish(NativeProfile.Build built,
                                 Function<NativeProfile.Build, T> conversion) {
        boolean published = false;
        try {
            var result = conversion.apply(built);
            published = true;
            return result;
        } finally {
            if (!published)
                built.profile().ifPresent(NativeProfile::close);
        }
    }
    private static Optional<NavigationRequest.Report> navigation(NativeProfile.Build built) {
        return built.profile().map(
            child
            -> new NavigationRequest.Report(
                built.report().statistics().work(),
                child.navigationConfiguration(false).orElseThrow(
                    () -> new LinkageError("Missing resolved navigation configuration")),
                child.navigationConfiguration(true)));
    }
    private static MovementRequest.Report movement(NativeProfile.Build built) {
        var facts = built.report();
        var stats = facts.statistics();
        return new MovementRequest.Report(
            facts.status(), stats.work(), facts.movementIssue(), navigation(built),
            built.profile().flatMap(child -> child.movementConfiguration(false)),
            built.profile().flatMap(child -> child.movementConfiguration(true)),
            stats.conversionPeakBytes(),
            stats.tables()
                .map(ProfileComposition.TableStatistics::movementResidentBytes)
                .orElse(0L),
            stats.tables().map(ProfileComposition.TableStatistics::movementPeakBytes).orElse(0L));
    }
    static NativeProfile.NavigationBuild resolve(NativeProfile root, NavigationRequest request,
                                                 NavigationRequest.Limits limits) {
        Objects.requireNonNull(root);
        Objects.requireNonNull(request);
        Objects.requireNonNull(limits);
        return call(() -> {
            // Fixed scalar overrides: O(1) conversion, no key/array backing or
            // new table payload. Native resolution still checks inherited caps.
            var caps = new NativeProfile.RequestLimits(
                limits.work(), NativeProfile.controls().peerBytes(),
                new NativeProfile.ConversionLimits(0, 0, 0, 0), resolution(limits, 0));
            return publish(root.request(input(request, Optional.empty()), caps),
                           built
                           -> new NativeProfile.NavigationBuild(built.report(), built.profile(),
                                                                navigation(built)));
        });
    }
    static NativeProfile.MovementBuild resolve(NativeProfile root, NavigationRequest request,
                                               MovementRequest movements,
                                               MovementRequest.Limits limits) {
        Objects.requireNonNull(root);
        Objects.requireNonNull(request);
        Objects.requireNonNull(movements);
        Objects.requireNonNull(limits);
        return call(() -> {
            // S keys/P patches/K bytes/D durations are converted only in the
            // shared native decoder, under one grant and capped PMR. Fixed
            // navigation/peer controls and VM storage remain separate counters.
            var caps = new NativeProfile.RequestLimits(
                limits.navigation().work(), NativeProfile.controls().peerBytes(),
                new NativeProfile.ConversionLimits(
                    Math.min(limits.inputBytes(), limits.wireBytes()), limits.inputBytes(), 0, 0),
                resolution(limits.navigation(), limits.movementBytes()));
            return publish(root.request(input(request, Optional.of(movements)), caps),
                           built
                           -> new NativeProfile.MovementBuild(built.report(), built.profile(),
                                                              movement(built)));
        });
    }
    static NativeProfile.SectionsBuild resolve(NativeProfile root, NavigationRequest request,
                                               NavigationSections sections,
                                               Optional<MovementRequest> movements,
                                               NavigationSections.Limits limits) {
        Objects.requireNonNull(root);
        Objects.requireNonNull(request);
        Objects.requireNonNull(sections);
        Objects.requireNonNull(movements);
        Objects.requireNonNull(limits);
        return call(() -> {
            var m = limits.movement();
            var n = m.navigation();
            var caps = new NativeProfile.RequestLimits(
                n.work(), NativeProfile.controls().peerBytes(),
                new NativeProfile.ConversionLimits(Math.min(m.inputBytes(), m.wireBytes()),
                                                   m.inputBytes(), limits.maximumSmoothingPasses(),
                                                   n.followingCandidates()),
                new NativeProfile.ResolutionLimits(
                    n.strategyKeyBytes(), n.movements(), n.movementKeyBytes(), n.durations(),
                    m.movementBytes(), n.followingCandidates(), limits.followingBytes()));
            return publish(root.request(ProfileSections.input(request, sections, movements), caps),
                           built -> {
                               var details = ProfileSections.report(built, movement(built), limits);
                               return new NativeProfile.SectionsBuild(built.report(),
                                                                      built.profile(), details);
                           });
        });
    }
}
