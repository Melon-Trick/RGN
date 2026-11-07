// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import rgn.GroundSession.Change;
import rgn.GroundSession.Input;
import rgn.GroundSession.Report;
import rgn.NavigationSession.Departure;
import rgn.NavigationSession.Strategy;
import rgn.VolumePlanner.SessionInput;
import rgn.internal.ffm.RgnGroundChange;
import rgn.internal.ffm.RgnGroundInput;
import rgn.internal.ffm.RgnGroundSessionInput;
import rgn.internal.ffm.RgnSessionDeparture;
import rgn.internal.ffm.RgnSessionReport;
import rgn.internal.ffm.RgnVolumeInput;
import rgn.internal.ffm.RgnVolumeSessionInput;

final class SessionWire {
    private SessionWire() {}

    static MemorySegment input(Arena arena, Input input, Strategy strategy) {
        var output = RgnGroundSessionInput.allocate(arena);
        var ground = RgnGroundSessionInput.ground(output);
        GroundWire.writeInput(ground, input.ground());
        RgnGroundInput.strategy(ground, strategy.wire);
        GroundWire.write(RgnGroundSessionInput.source(output), input.source());
        GroundWire.write(RgnGroundSessionInput.graph(output), input.graph());
        RgnGroundSessionInput.searchScratchBytes(output, input.searchScratchBytes());
        RgnGroundSessionInput.changedStates(output, input.changedStates());
        return output;
    }

    static MemorySegment input(Arena arena, SessionInput input, Strategy strategy) {
        var output = RgnVolumeSessionInput.allocate(arena);
        var volume = RgnVolumeSessionInput.volume(output);
        VolumeWire.writeInput(volume, input.volume());
        RgnVolumeInput.strategy(volume, strategy.wire);
        GroundWire.write(RgnVolumeSessionInput.source(output), input.source());
        GroundWire.write(RgnVolumeSessionInput.graph(output), input.graph());
        RgnVolumeSessionInput.searchScratchBytes(output, input.searchScratchBytes());
        RgnVolumeSessionInput.changedStates(output, input.changedStates());
        return output;
    }

    static MemorySegment change(Arena arena, Change change) {
        var output = RgnGroundChange.allocate(arena);
        GroundWire.write(RgnGroundChange.source(output), change.source());
        GroundWire.write(RgnGroundChange.fromGraph(output), change.fromGraph());
        GroundWire.write(RgnGroundChange.toGraph(output), change.toGraph());
        GroundWire.write(RgnGroundChange.request(output), change.request());
        GroundWire.write(RgnGroundChange.world(output), change.world());
        RgnGroundChange.work(output, change.work());
        RgnGroundChange.inputBytes(output, change.inputBytes());
        return output;
    }

    static MemorySegment departure(Arena arena, Departure departure) {
        var output = RgnSessionDeparture.allocate(arena);
        GroundWire.write(RgnSessionDeparture.source(output), departure.source());
        GroundWire.write(RgnSessionDeparture.graph(output), departure.graph());
        GroundWire.write(RgnSessionDeparture.fromRequest(output), departure.fromRequest());
        GroundWire.write(RgnSessionDeparture.request(output), departure.request());
        RgnSessionDeparture.initial(output, departure.initial());
        RgnSessionDeparture.work(output, departure.work());
        return output;
    }

    static Report report(MemorySegment output) {
        var plan = RgnSessionReport.plan(output);
        return new Report(GroundWire.report(plan),
            GroundWire.revision(RgnSessionReport.source(output)),
            GroundWire.revision(RgnSessionReport.graph(output)),
            GroundWire.revision(RgnSessionReport.request(output)),
            GroundWire.revision(RgnSessionReport.snapshotWorld(output)),
            GroundWire.revision(RgnSessionReport.liveWorld(output)),
            RgnSessionReport.episode(output), RgnSessionReport.totalSearchWork(output));
    }
}
