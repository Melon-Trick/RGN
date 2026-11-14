// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.profile;

import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnNavigationCaptureLimits;
import rgn.internal.ffm.RgnNavigationCompositionLimits;
import rgn.internal.ffm.RgnNavigationCompositionReport;
import rgn.internal.ffm.RgnNavigationProfileComposition;
import rgn.internal.ffm.RgnNavigationRepairSelection;
import rgn.internal.ffm.RgnNavigationSearchSelection;
import rgn.internal.ffm.RgnNavigationSmoothingSelection;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.configuration.MovementRequestWire;
import rgn.internal.transport.configuration.NavigationSectionsWire;
import rgn.internal.navigation.AlgorithmKey;
import rgn.internal.navigation.SmoothingSelection;
import rgn.internal.transport.search.AlgorithmKeyWire;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.navigation.configuration.NavigationRequest.Search;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.profile.ProfileComposition.Settings;
import rgn.support.Revision;

/** Data-only codec of the native constructor. No layer merge or algorithm implementation. */
public final class ProfileCompositionWire {
    private ProfileCompositionWire() {}
    public record
        Input(Settings settings, AlgorithmKey search, Search searchLimits, AlgorithmKey repair,
              long repairScratch, long repairChanged, Revision repairRevision,
              SmoothingSelection smoothing, NavigationSections additions) {}
    public static MemorySegment additions(SteeringWire wire, Input input) {
        return input.additions() == null
            ? MemorySegment.NULL
            : NavigationSectionsWire.request(
                  wire, input.additions(),
                  input.additions()
                      .following()
                      .map(NavigationSections.Following::maximumCandidates)
                      .orElse(0L));
    }
    public static MemorySegment write(SteeringWire wire, Input input) {
        var output = RgnNavigationProfileComposition.allocate(wire);
        var settings = input.settings();
        GeometryWire.write(RgnNavigationProfileComposition.common(output),
                           settings.revisions().common());
        GeometryWire.write(RgnNavigationProfileComposition.effective(output),
                           settings.revisions().effective());
        var capture = RgnNavigationProfileComposition.capture(output);
        var limits = settings.capture();
        RgnNavigationCaptureLimits.maximumKeyBytes(capture, limits.maximumKeyBytes());
        RgnNavigationCaptureLimits.maximumPasses(capture, limits.maximumPasses());
        RgnNavigationCaptureLimits.maximumWeights(capture, limits.maximumWeights());
        RgnNavigationCaptureLimits.maximumMovementItems(capture, limits.maximumMovementItems());
        RgnNavigationCaptureLimits.maximumDurations(capture, limits.maximumDurations());
        RgnNavigationCaptureLimits.maximumBytes(capture, limits.maximumBytes());
        var setup = RgnNavigationProfileComposition.setup(output);
        RgnNavigationCompositionLimits.maximumKeyBytes(setup, settings.staging().maximumKeyBytes());
        RgnNavigationCompositionLimits.maximumPasses(setup, settings.staging().maximumPasses());
        RgnNavigationCompositionLimits.maximumBytes(setup, settings.staging().maximumBytes());
        RgnNavigationCompositionLimits.maximumFollowingWeights(
            setup, settings.staging().maximumFollowingWeights());
        RgnNavigationProfileComposition.maximumStrategyKeyBytes(output,
                                                                settings.maximumStrategyKeyBytes());
        if (input.search() != null) {
            var selected = RgnNavigationSearchSelection.allocate(wire);
            AlgorithmKeyWire.write(input.search(), RgnNavigationSearchSelection.strategy(selected),
                                   wire);
            RgnNavigationSearchSelection.maximumStates(selected, input.searchLimits().states());
            RgnNavigationSearchSelection.maximumQueueEntries(selected,
                                                             input.searchLimits().queueEntries());
            RgnNavigationSearchSelection.maximumBytes(selected, input.searchLimits().bytes());
            RgnNavigationProfileComposition.search(output, selected);
        }
        if (input.repair() != null) {
            var selected = RgnNavigationRepairSelection.allocate(wire);
            AlgorithmKeyWire.write(input.repair(), RgnNavigationRepairSelection.strategy(selected),
                                   wire);
            GeometryWire.write(RgnNavigationRepairSelection.revision(selected),
                               input.repairRevision());
            RgnNavigationRepairSelection.maximumScratchBytes(selected, input.repairScratch());
            RgnNavigationRepairSelection.maximumChangedStates(selected, input.repairChanged());
            RgnNavigationProfileComposition.repair(output, selected);
        }
        if (input.smoothing() != null) {
            var selected = RgnNavigationSmoothingSelection.allocate(wire);
            RgnNavigationSmoothingSelection.parameters(
                selected, SmoothingWire.write(wire, input.smoothing().parameters()));
            var passes = RgnSteeringKey.allocateArray(input.smoothing().strategies().size(), wire);
            for (int i = 0; i < input.smoothing().strategies().size(); ++i)
                AlgorithmKeyWire.write(input.smoothing().strategies().get(i),
                                       RgnSteeringKey.asSlice(passes, i), wire);
            RgnNavigationSmoothingSelection.passes(selected, passes);
            RgnNavigationSmoothingSelection.passCount(selected,
                                                      input.smoothing().strategies().size());
            RgnNavigationProfileComposition.smoothing(output, selected);
        }
        return output;
    }
    public static ProfileComposition.Report read(MemorySegment value, long wireBytes) {
        return new ProfileComposition.Report(
            NativeStatus.decode(RgnNavigationCompositionReport.status(value)),
            MovementRequestWire.issue(RgnNavigationCompositionReport.movementIssue(value)),
            RgnNavigationCompositionReport.work(value), wireBytes,
            RgnNavigationCompositionReport.conversionPeakBytes(value),
            new ProfileComposition.CaptureStatistics(
                RgnNavigationCompositionReport.captureWork(value),
                RgnNavigationCompositionReport.captureKeyBytes(value),
                RgnNavigationCompositionReport.capturePasses(value),
                RgnNavigationCompositionReport.captureWeights(value),
                RgnNavigationCompositionReport.captureMovementItems(value),
                RgnNavigationCompositionReport.captureDurations(value),
                RgnNavigationCompositionReport.captureResidentBytes(value),
                RgnNavigationCompositionReport.capturePeakBytes(value),
                RgnNavigationCompositionReport.captureQuotaControlBytes(value)),
            new ProfileComposition.StagingStatistics(
                RgnNavigationCompositionReport.compositionWork(value),
                RgnNavigationCompositionReport.keyBytes(value),
                RgnNavigationCompositionReport.passes(value),
                RgnNavigationCompositionReport.compositionResidentBytes(value),
                RgnNavigationCompositionReport.compositionPeakBytes(value),
                RgnNavigationCompositionReport.compositionQuotaControlBytes(value),
                RgnNavigationCompositionReport.followingWeights(value)),
            new ProfileComposition.TableStatistics(
                RgnNavigationCompositionReport.movementResidentBytes(value),
                RgnNavigationCompositionReport.movementPeakBytes(value),
                RgnNavigationCompositionReport.followingResidentBytes(value),
                RgnNavigationCompositionReport.followingPeakBytes(value)));
    }
}
