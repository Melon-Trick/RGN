// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.MovementRequest.Configuration;
import rgn.MovementRequest.Issue;
import rgn.MovementRequest.Report;
import rgn.internal.ffm.RgnMovementConfigurationReport;
import rgn.internal.ffm.RgnMovementGeneration;
import rgn.internal.ffm.RgnMovementObjective;
import rgn.internal.ffm.RgnMovementOverride;
import rgn.internal.ffm.RgnMovementRequest;
import rgn.internal.ffm.RgnMovementRequestPolicy;
import rgn.internal.ffm.RgnMovementRequestReport;
import rgn.internal.ffm.RgnMovementResolutionLimits;
import rgn.internal.ffm.RgnNavigationRequestReport;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.steering.SteeringWire;
import rgn.support.Status;

import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

final class MovementRequestWire {
    private MovementRequestWire() {
    }
    static MemorySegment policy(Arena call, MovementRequest.Policy policy) {
        var value = RgnMovementRequestPolicy.allocate(call);
        RgnMovementRequestPolicy.selection(value, policy.selection() ? 1 : 0);
        RgnMovementRequestPolicy.objective(value, policy.objective() ? 1 : 0);
        RgnMovementRequestPolicy.generation(value, policy.generation() ? 1 : 0);
        return value;
    }
    static MemorySegment request(SteeringWire wire, MovementRequest input,
                                 MovementRequest.Limits limits) {
        var nativeLimits = limits.navigation();
        if (input.overrides().size() > nativeLimits.movements() ||
            input.selection().map(value -> value.size() > nativeLimits.movements()).orElse(false))
            throw BindingFailures.inputLimit();
        var value = RgnMovementRequest.allocate(wire);
        if (input.selection().isPresent()) {
            var keys = input.selection().orElseThrow();
            var selection = RgnSteeringKey.allocateArray(keys.size(), wire);
            for (int i = 0; i < keys.size(); ++i)
                wire.writeProfileKey(RgnSteeringKey.asSlice(selection, i), keys.get(i));
            RgnMovementRequest.hasSelection(value, 1);
            RgnMovementRequest.selection(value, selection);
            RgnMovementRequest.selectionCount(value, keys.size());
        }
        var patches = RgnMovementOverride.allocateArray(input.overrides().size(), wire);
        long durations = 0;
        // R patches, K UTF-16 key units and D durations: O(R+K+D) conversion,
        // bounded native wire storage; no planner or permission logic in Java.
        for (int i = 0; i < input.overrides().size(); ++i) {
            var patch = input.overrides().get(i);
            var target = RgnMovementOverride.asSlice(patches, i);
            wire.writeProfileKey(RgnMovementOverride.key(target), patch.key());
            if (patch.objective().isPresent()) {
                var objective = patch.objective().orElseThrow();
                var fields = RgnMovementObjective.allocate(wire);
                GroundWire.write(RgnMovementObjective.model(fields), objective.model());
                RgnMovementObjective.costPerSecond(fields, objective.costPerSecond());
                RgnMovementObjective.fixedCost(fields, objective.fixedCost());
                RgnMovementObjective.priority(fields, objective.priority());
                RgnMovementOverride.objective(target, fields);
            }
            if (patch.generation().isPresent()) {
                var generation = patch.generation().orElseThrow();
                if (generation.durations().size() > nativeLimits.durations() - durations)
                    throw BindingFailures.inputLimit();
                durations += generation.durations().size();
                var fields = RgnMovementGeneration.allocate(wire);
                var values = wire.allocate(JAVA_DOUBLE, generation.durations().size());
                for (int j = 0; j < generation.durations().size(); ++j)
                    values.setAtIndex(JAVA_DOUBLE, j, generation.durations().get(j));
                RgnMovementGeneration.maximumDistance(fields, generation.maximumDistance());
                RgnMovementGeneration.durations(fields, values);
                RgnMovementGeneration.durationCount(fields, generation.durations().size());
                RgnMovementOverride.generation(target, fields);
            }
        }
        RgnMovementRequest.overrides(value, patches);
        RgnMovementRequest.overrideCount(value, input.overrides().size());
        return value;
    }
    static MemorySegment limits(Arena call, MovementRequest.Limits input) {
        var value = RgnMovementResolutionLimits.allocate(call);
        RgnMovementResolutionLimits.navigation(value).copyFrom(
            NavigationRequestWire.limits(call, input.navigation()));
        RgnMovementResolutionLimits.inputBytes(value, input.inputBytes());
        RgnMovementResolutionLimits.movementBytes(value, input.movementBytes());
        return value;
    }
    static Report report(MemorySegment value) {
        var navigation = RgnMovementRequestReport.navigation(value);
        var status = NativeStatus.decode(RgnNavigationRequestReport.status(navigation));
        boolean ready = status == Status.READY;
        return new Report(
            status, RgnNavigationRequestReport.work(navigation),
            Issue.fromWire(RgnMovementRequestReport.movementIssue(value)),
            ready ? Optional.of(NavigationRequestWire.report(navigation)) : Optional.empty(),
            ready ? Optional.of(configuration(RgnMovementRequestReport.configuration(value)))
                  : Optional.empty(),
            ready && RgnNavigationRequestReport.hasRepair(navigation) != 0
                ? Optional.of(configuration(RgnMovementRequestReport.repair(value)))
                : Optional.empty(),
            RgnMovementRequestReport.inputPeakBytes(value),
            RgnMovementRequestReport.tablesResidentBytes(value),
            RgnMovementRequestReport.tablesPeakBytes(value));
    }
    private static Configuration configuration(MemorySegment value) {
        return new Configuration(
            GroundWire.revision(RgnMovementConfigurationReport.effective(value)),
            GroundWire.revision(RgnMovementConfigurationReport.catalogue(value)),
            GroundWire.revision(RgnMovementConfigurationReport.profile(value)),
            RgnMovementConfigurationReport.hasRequest(value) != 0
                ? Optional.of(GroundWire.revision(RgnMovementConfigurationReport.request(value)))
                : Optional.empty(),
            NavigationRequestWire.origin(RgnMovementConfigurationReport.selectionOrigin(value)),
            RgnMovementConfigurationReport.sharedTable(value) != 0,
            RgnMovementConfigurationReport.selected(value),
            RgnMovementConfigurationReport.sharedEntries(value),
            RgnMovementConfigurationReport.changedEntries(value),
            RgnMovementConfigurationReport.residentBytes(value),
            RgnMovementConfigurationReport.peakBytes(value),
            RgnMovementConfigurationReport.quotaControlBytes(value));
    }
}
