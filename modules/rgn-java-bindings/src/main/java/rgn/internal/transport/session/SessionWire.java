// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.session;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnGroundChange;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnGroundSessionInput;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSessionDeparture;
import rgn.internal.ffm.RgnSessionPathStep;
import rgn.internal.ffm.RgnSessionReport;
import rgn.internal.ffm.RgnSessionStoppedDeparture;
import rgn.internal.ffm.RgnVolumeInput;
import rgn.internal.ffm.RgnVolumeSessionInput;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.execution.ExecutionWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.PlanWire;
import rgn.internal.transport.search.SearchWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.navigation.ground.GroundSession.Input;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession.Change;
import rgn.navigation.session.NavigationSession.Departure;
import rgn.navigation.session.NavigationSession.Disposition;
import rgn.navigation.session.NavigationSession.PathStep;
import rgn.navigation.session.NavigationSession.Report;
import rgn.navigation.session.NavigationSession.StoppedDeparture;
import rgn.navigation.volume.VolumePlanner.SessionInput;

public final class SessionWire {
    private SessionWire() {}

    public static MemorySegment input(Arena arena, Input input, IncrementalStrategy strategy) {
        var output = RgnGroundSessionInput.allocate(arena);
        var ground = RgnGroundSessionInput.ground(output);
        GroundWire.writeInput(ground, input.ground());
        RgnGroundInput.strategy(ground, SearchWire.strategy(strategy));
        GeometryWire.write(RgnGroundSessionInput.source(output), input.source());
        GeometryWire.write(RgnGroundSessionInput.graph(output), input.graph());
        RgnGroundSessionInput.searchScratchBytes(output, input.searchScratchBytes());
        RgnGroundSessionInput.changedStates(output, input.changedStates());
        return output;
    }

    public static MemorySegment input(
        Arena arena, SessionInput input, IncrementalStrategy strategy) {
        var output = RgnVolumeSessionInput.allocate(arena);
        var volume = RgnVolumeSessionInput.volume(output);
        VolumeWire.writeInput(volume, input.volume());
        RgnVolumeInput.strategy(volume, SearchWire.strategy(strategy));
        GeometryWire.write(RgnVolumeSessionInput.source(output), input.source());
        GeometryWire.write(RgnVolumeSessionInput.graph(output), input.graph());
        RgnVolumeSessionInput.searchScratchBytes(output, input.searchScratchBytes());
        RgnVolumeSessionInput.changedStates(output, input.changedStates());
        return output;
    }

    public static MemorySegment change(Arena arena, Change change) {
        var output = RgnGroundChange.allocate(arena);
        GeometryWire.write(RgnGroundChange.source(output), change.source());
        GeometryWire.write(RgnGroundChange.fromGraph(output), change.fromGraph());
        GeometryWire.write(RgnGroundChange.toGraph(output), change.toGraph());
        GeometryWire.write(RgnGroundChange.request(output), change.request());
        GeometryWire.write(RgnGroundChange.world(output), change.world());
        RgnGroundChange.work(output, change.work());
        RgnGroundChange.inputBytes(output, change.inputBytes());
        return output;
    }

    public static MemorySegment departure(Arena arena, Departure departure) {
        var output = RgnSessionDeparture.allocate(arena);
        writeDeparture(output, departure);
        return output;
    }

    private static void writeDeparture(MemorySegment output, Departure departure) {
        GeometryWire.write(RgnSessionDeparture.source(output), departure.source());
        GeometryWire.write(RgnSessionDeparture.graph(output), departure.graph());
        GeometryWire.write(RgnSessionDeparture.fromRequest(output), departure.fromRequest());
        GeometryWire.write(RgnSessionDeparture.request(output), departure.request());
        RgnSessionDeparture.initial(output, departure.initial());
        RgnSessionDeparture.work(output, departure.work());
    }

    public static MemorySegment stoppedDeparture(Arena arena, StoppedDeparture departure) {
        var output = RgnSessionStoppedDeparture.allocate(arena);
        writeDeparture(RgnSessionStoppedDeparture.departure(output), departure.departure());
        ExecutionWire.write(
            RgnSessionStoppedDeparture.observation(output), departure.observation());
        RgnSessionStoppedDeparture.hasConnector(output, departure.connector().isPresent() ? 1 : 0);
        RgnSessionStoppedDeparture.connector(output, departure.connector().orElse(0));
        return output;
    }

    public static PathStep pathStep(MemorySegment input) {
        return new PathStep(RgnSessionPathStep.state(input),
            RgnSessionPathStep.hasAction(input) == 0
                ? OptionalLong.empty()
                : OptionalLong.of(RgnSessionPathStep.action(input)));
    }

    public static Report report(MemorySegment output) {
        var plan = RgnSessionReport.plan(output);
        return new Report(PlanWire.report(plan),
            GeometryWire.revision(RgnSessionReport.source(output)),
            GeometryWire.revision(RgnSessionReport.graph(output)),
            GeometryWire.revision(RgnSessionReport.request(output)),
            GeometryWire.revision(RgnSessionReport.snapshotWorld(output)),
            GeometryWire.revision(RgnSessionReport.liveWorld(output)),
            RgnSessionReport.episode(output), RgnSessionReport.totalSearchWork(output));
    }

    // Six closed codes: O(1) comparisons, no per-call table or allocation.
    // Excludes one-time FFM class initialization; Java ordinals are never ABI values.
    public static Disposition disposition(int code) {
        if (code == RgnNative.rgnRepairAccepted())
            return Disposition.ACCEPTED;
        if (code == RgnNative.rgnRepairBusy())
            return Disposition.BUSY;
        if (code == RgnNative.rgnRepairTerminal())
            return Disposition.TERMINAL;
        if (code == RgnNative.rgnRepairInvalid())
            return Disposition.INVALID;
        if (code == RgnNative.rgnRepairRestartRequired())
            return Disposition.RESTART_REQUIRED;
        if (code == RgnNative.rgnRepairRefused())
            return Disposition.REFUSED;
        throw new LinkageError("Unknown RGN repair disposition " + code);
    }
}
