// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.movement;

import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.ffm.RgnMovementCatalogueEntry;
import rgn.internal.ffm.RgnMovementCatalogueInput;
import rgn.internal.ffm.RgnMovementCatalogueReport;
import rgn.internal.ffm.RgnMovementCatalogueRow;
import rgn.internal.ffm.RgnMovementCatalogueUse;
import rgn.internal.ffm.RgnMovementDefinition;
import rgn.internal.ffm.RgnMovementDescription;
import rgn.internal.ffm.RgnMovementGeneration;
import rgn.internal.ffm.RgnMovementObjective;
import rgn.internal.ffm.RgnMovementOverride;
import rgn.internal.ffm.RgnMovementProfileOverride;
import rgn.internal.ffm.RgnMovementTransfer;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnVelocityInterval;
import rgn.internal.runtime.movement.NativeMovementModel;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.movement.GravityTransfer;
import rgn.movement.GravityTransfer.Interval;
import rgn.movement.catalogue.MovementCatalogue.Definition;
import rgn.movement.catalogue.MovementCatalogue.Declared;
import rgn.movement.MovementDescription;
import rgn.movement.catalogue.MovementCatalogue.Entry;
import rgn.movement.catalogue.MovementCatalogue.EntryInfo;
import rgn.movement.catalogue.MovementCatalogue.Generation;
import rgn.movement.catalogue.MovementCatalogue.Hosted;
import rgn.movement.catalogue.MovementCatalogue.InspectionLimits;
import rgn.movement.catalogue.MovementCatalogue.Limits;
import rgn.movement.catalogue.MovementCatalogue.Patch;
import rgn.movement.catalogue.MovementCatalogue.Report;
import rgn.movement.catalogue.MovementCatalogue.Statistics;
import rgn.navigation.configuration.MovementRequest;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;

/** Values only. Catalogue validation, revision rules and profile resolution remain native. */
public final class MovementCatalogueWire {
    private MovementCatalogueWire() {}
    public static MemorySegment input(SteeringWire wire, MemorySegment base, Revision revision,
                                      List<Entry> added, List<Entry> replaced, Limits limits) {
        if (added.size() > limits.maximumEntries() ||
            replaced.size() > limits.maximumEntries() - added.size())
            throw BindingFailures.inputLimit();
        var value = RgnMovementCatalogueInput.allocate(wire);
        RgnMovementCatalogueInput.base(value, base);
        GeometryWire.write(RgnMovementCatalogueInput.revision(value), revision);
        long[] remaining = {limits.maximumDurations()};
        RgnMovementCatalogueInput.entries(value,
                                          rows(wire, added, remaining, limits.maximumKeyBytes()));
        RgnMovementCatalogueInput.replacements(
            value, rows(wire, replaced, remaining, limits.maximumKeyBytes()));
        RgnMovementCatalogueInput.entryCount(value, added.size());
        RgnMovementCatalogueInput.replacementCount(value, replaced.size());
        RgnMovementCatalogueInput.maximumEntries(value, limits.maximumEntries());
        RgnMovementCatalogueInput.maximumKeyBytes(value, limits.maximumKeyBytes());
        RgnMovementCatalogueInput.maximumDurations(value, limits.maximumDurations());
        RgnMovementCatalogueInput.maximumBytes(value, limits.maximumBytes());
        RgnMovementCatalogueInput.conversionBytes(value, limits.conversionBytes());
        RgnMovementCatalogueInput.work(value, limits.work());
        return value;
    }
    private static MemorySegment rows(SteeringWire wire, List<Entry> values, long[] remaining,
                                      long maximumKeyBytes) {
        var rows = RgnMovementCatalogueRow.allocateArray(values.size(), wire);
        // N changed rows, K key units, D durations: O(N+K+D) conversion and
        // wire storage. Native sorting/physics/model payload and VM metadata are separate.
        for (int index = 0; index < values.size(); ++index) {
            var source = values.get(index);
            var target = RgnMovementCatalogueRow.asSlice(rows, index);
            key(wire, RgnMovementCatalogueRow.key(target), source.key(), maximumKeyBytes);
            definition(wire, RgnMovementCatalogueRow.definition(target), source.definition());
            var generation = source.generation();
            // N inline generation records already exist in the row array. Direct
            // writes avoid O(N) temporary fixed records; O(N+D) time/values for
            // D durations is unchanged. Native model/payload costs are excluded.
            writeGeneration(wire, RgnMovementCatalogueRow.generation(target),
                            generation.maximumDistance(), generation.durations(), remaining[0]);
            remaining[0] -= generation.durations().size();
        }
        return rows;
    }
    public static void key(SteeringWire wire, MemorySegment output, String key, long maximumBytes) {
        // Syntax is distinct from caller capacity. Preserve native MemoryLimit
        // for insufficient storage; invalid UTF-16/empty keys remain Invalid.
        if (key.length() > maximumBytes ||
            SteeringWire.keyBytes(key, Long.MAX_VALUE) > maximumBytes)
            throw BindingFailures.inputLimit();
        wire.writeProfileKey(output, key);
    }
    public static void definition(SteeringWire wire, MemorySegment output, Definition value) {
        GeometryWire.write(RgnMovementDefinition.model(output), value.revision());
        if (value instanceof Hosted hosted) {
            RgnMovementDefinition.hosted(output, NativeMovementModel.handle(hosted.model()));
            return;
        }
        var source = ((Declared)value).description();
        var target = RgnMovementDescription.allocate(wire);
        RgnMovementDescription.maximumSpeed(target, source.maximumSpeed());
        RgnMovementDescription.maximumAcceleration(target, source.maximumAcceleration());
        RgnMovementDescription.maximumRange(target, source.maximumRange());
        RgnMovementDescription.maximumDuration(target, source.maximumDuration());
        RgnMovementDescription.costPerSecond(target, source.costPerSecond());
        RgnMovementDescription.fixedCost(target, source.fixedCost());
        RgnMovementDescription.priority(target, source.priority());
        RgnMovementDescription.metric(target, MovementWire.metric(source.metric()));
        RgnMovementDescription.contact(target, MovementWire.contact(source.contact()));
        RgnMovementDescription.endpoints(target, MovementWire.endpoints(source.endpoints()));
        RgnMovementDescription.poseFromWorld(target, source.poseFromWorld() ? 1 : 0);
        if (source.maximumControlAcceleration().isPresent()) {
            RgnMovementDescription.hasMaximumControlAcceleration(target, 1);
            RgnMovementDescription.maximumControlAcceleration(
                target, source.maximumControlAcceleration().getAsDouble());
        }
        if (source.transfer().isPresent()) {
            var transfer = RgnMovementTransfer.allocate(wire);
            var data = source.transfer().orElseThrow();
            interval(RgnMovementTransfer.departureVelocity(transfer), data.departureVelocity());
            interval(RgnMovementTransfer.arrivalVelocity(transfer), data.arrivalVelocity());
            interval(RgnMovementTransfer.initialChange(transfer), data.initialChange());
            interval(RgnMovementTransfer.terminalChange(transfer), data.terminalChange());
            RgnMovementDescription.transfer(target, transfer);
        }
        RgnMovementDefinition.description(output, target);
    }
    private static void interval(MemorySegment output, Interval value) {
        RgnVelocityInterval.minimum(output, value.minimum());
        RgnVelocityInterval.maximum(output, value.maximum());
    }
    private static Interval interval(MemorySegment input) {
        return new Interval(RgnVelocityInterval.minimum(input), RgnVelocityInterval.maximum(input));
    }
    public static MemorySegment use(SteeringWire wire, MemorySegment catalogue, List<Patch> patches,
                                    long maximumDurations) {
        var result = RgnMovementCatalogueUse.allocate(wire);
        RgnMovementCatalogueUse.catalogue(result, catalogue);
        RgnMovementCatalogueUse.maximumSelectedDurations(result, maximumDurations);
        var output = RgnMovementProfileOverride.allocateArray(patches.size(), wire);
        long durations = 0;
        for (int index = 0; index < patches.size(); ++index) {
            var patch = patches.get(index);
            var row = RgnMovementProfileOverride.asSlice(output, index);
            durations += writeOverride(wire, RgnMovementProfileOverride.values(row), patch.values(),
                                       maximumDurations - durations);
            if (patch.definition().isPresent()) {
                var definition = RgnMovementDefinition.allocate(wire);
                definition(wire, definition, patch.definition().orElseThrow());
                RgnMovementProfileOverride.definition(row, definition);
            }
        }
        RgnMovementCatalogueUse.overrides(result, output);
        RgnMovementCatalogueUse.overrideCount(result, patches.size());
        return result;
    }
    private static long writeOverride(SteeringWire wire, MemorySegment target,
                                      MovementRequest.Patch patch, long maximumDurations) {
        wire.writeProfileKey(RgnMovementOverride.key(target), patch.key());
        if (patch.objective().isPresent()) {
            var objective = patch.objective().orElseThrow();
            var fields = RgnMovementObjective.allocate(wire);
            GeometryWire.write(RgnMovementObjective.model(fields), objective.model());
            RgnMovementObjective.costPerSecond(fields, objective.costPerSecond());
            RgnMovementObjective.fixedCost(fields, objective.fixedCost());
            RgnMovementObjective.priority(fields, objective.priority());
            RgnMovementOverride.objective(target, fields);
        }
        if (patch.generation().isPresent()) {
            var generation = patch.generation().orElseThrow();
            var fields = generation(wire, generation.maximumDistance(), generation.durations(),
                                    maximumDurations);
            RgnMovementOverride.generation(target, fields);
        }
        return patch.generation().map(value -> (long)value.durations().size()).orElse(0L);
    }
    private static MemorySegment generation(SteeringWire wire, double distance,
                                            List<Double> durations, long maximumDurations) {
        if (durations.size() > maximumDurations)
            throw BindingFailures.inputLimit();
        var fields = RgnMovementGeneration.allocate(wire);
        writeGeneration(wire, fields, distance, durations, maximumDurations);
        return fields;
    }
    private static void writeGeneration(SteeringWire wire, MemorySegment fields, double distance,
                                        List<Double> durations, long maximumDurations) {
        if (durations.size() > maximumDurations)
            throw BindingFailures.inputLimit();
        var values = wire.allocate(JAVA_DOUBLE, durations.size());
        for (int index = 0; index < durations.size(); ++index)
            values.setAtIndex(JAVA_DOUBLE, index, durations.get(index));
        RgnMovementGeneration.maximumDistance(fields, distance);
        RgnMovementGeneration.durations(fields, values);
        RgnMovementGeneration.durationCount(fields, durations.size());
    }
    public static Report report(Status status, MemorySegment input, long wireBytes) {
        var stats = new Statistics(
            GeometryWire.revision(RgnMovementCatalogueReport.revision(input)),
            RgnMovementCatalogueReport.entries(input), RgnMovementCatalogueReport.keyBytes(input),
            RgnMovementCatalogueReport.durations(input),
            RgnMovementCatalogueReport.sharedEntries(input),
            RgnMovementCatalogueReport.externalModels(input),
            RgnMovementCatalogueReport.residentBytes(input),
            RgnMovementCatalogueReport.peakBytes(input),
            RgnMovementCatalogueReport.quotaControlBytes(input),
            RgnMovementCatalogueReport.nativeWork(input), RgnMovementCatalogueReport.work(input),
            RgnMovementCatalogueReport.conversionPeakBytes(input),
            RgnMovementCatalogueReport.handleBytes(input));
        return new Report(status, issue(RgnMovementCatalogueReport.movementIssue(input)),
                          Optional.of(stats), wireBytes);
    }
    // Thirteen closed diagnostics: O(1) bounded decode, no per-call table allocation.
    private static MovementRequest.Issue issue(int wire) {
        if (wire == RgnNative.rgnMovementIssueNone())
            return MovementRequest.Issue.NONE;
        if (wire == RgnNative.rgnMovementIssueInvalid())
            return MovementRequest.Issue.INVALID;
        if (wire == RgnNative.rgnMovementIssueDuplicateKey())
            return MovementRequest.Issue.DUPLICATE_KEY;
        if (wire == RgnNative.rgnMovementIssueUnknownKey())
            return MovementRequest.Issue.UNKNOWN_KEY;
        if (wire == RgnNative.rgnMovementIssueRevisionConflict())
            return MovementRequest.Issue.REVISION_CONFLICT;
        if (wire == RgnNative.rgnMovementIssueStale())
            return MovementRequest.Issue.STALE;
        if (wire == RgnNative.rgnMovementIssueUnsupported())
            return MovementRequest.Issue.UNSUPPORTED;
        if (wire == RgnNative.rgnMovementIssueEntryLimit())
            return MovementRequest.Issue.ENTRY_LIMIT;
        if (wire == RgnNative.rgnMovementIssueKeyLimit())
            return MovementRequest.Issue.KEY_LIMIT;
        if (wire == RgnNative.rgnMovementIssueDurationLimit())
            return MovementRequest.Issue.DURATION_LIMIT;
        if (wire == RgnNative.rgnMovementIssueWorkLimit())
            return MovementRequest.Issue.WORK_LIMIT;
        if (wire == RgnNative.rgnMovementIssueMemoryLimit())
            return MovementRequest.Issue.MEMORY_LIMIT;
        if (wire == RgnNative.rgnMovementIssueAllocationFailure())
            return MovementRequest.Issue.ALLOCATION_FAILURE;
        throw new LinkageError("Unknown movement configuration issue: " + wire);
    }
    public static EntryInfo entry(SteeringWire wire, MemorySegment input, InspectionLimits limits) {
        String key = wire.readKey(RgnMovementCatalogueEntry.key(input));
        var generation = RgnMovementCatalogueEntry.generation(input);
        long count = RgnMovementGeneration.durationCount(generation);
        if (count < 0 || count > limits.maximumDurations() || count > Integer.MAX_VALUE)
            throw BindingFailures.inputLimit();
        // D durations: reserve/charge all copied values BEFORE allocating Java
        // references. O(K+D) time and retained data; VM headers/boxing excluded.
        wire.chargeCopy(Math.multiplyExact(count, JAVA_DOUBLE.byteSize()));
        var values = new ArrayList<Double>((int)count);
        var pointer = RgnMovementGeneration.durations(generation)
                          .reinterpret(Math.multiplyExact(count, JAVA_DOUBLE.byteSize()));
        for (int index = 0; index < count; ++index)
            values.add(pointer.getAtIndex(JAVA_DOUBLE, index));
        var description =
            RgnMovementCatalogueEntry.externalModel(input) != 0
                ? Optional.<MovementDescription>empty()
                : Optional.of(description(RgnMovementCatalogueEntry.description(input)));
        return new EntryInfo(
            key, GeometryWire.revision(RgnMovementCatalogueEntry.model(input)),
            new Generation(RgnMovementGeneration.maximumDistance(generation), values), description);
    }
    private static MovementDescription description(MemorySegment input) {
        var pointer = RgnMovementDescription.transfer(input);
        var transfer = Optional.<GravityTransfer>empty();
        if (!pointer.equals(MemorySegment.NULL)) {
            var data = pointer.reinterpret(RgnMovementTransfer.sizeof());
            transfer = Optional.of(
                new GravityTransfer(interval(RgnMovementTransfer.departureVelocity(data)),
                                    interval(RgnMovementTransfer.arrivalVelocity(data)),
                                    interval(RgnMovementTransfer.initialChange(data)),
                                    interval(RgnMovementTransfer.terminalChange(data))));
        }
        return new MovementDescription(
            RgnMovementDescription.maximumSpeed(input),
            RgnMovementDescription.maximumAcceleration(input),
            RgnMovementDescription.maximumRange(input),
            RgnMovementDescription.maximumDuration(input),
            RgnMovementDescription.costPerSecond(input), RgnMovementDescription.fixedCost(input),
            RgnMovementDescription.priority(input),
            MovementWire.metric(RgnMovementDescription.metric(input)),
            MovementWire.contact(RgnMovementDescription.contact(input)),
            MovementWire.endpoints(RgnMovementDescription.endpoints(input)),
            RgnMovementDescription.hasMaximumControlAcceleration(input) == 0
                ? OptionalDouble.empty()
                : OptionalDouble.of(RgnMovementDescription.maximumControlAcceleration(input)),
            RgnMovementDescription.poseFromWorld(input) != 0, transfer);
    }
}
