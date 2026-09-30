package fr.vriege.beyondthestar.internal.coordination.traffic;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativePreparedReservations;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationCbs;
import fr.vriege.beyondthestar.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.coordination.PreparedTrafficAgent;
import fr.vriege.beyondthestar.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.beyondthestar.navigation.coordination.Reservations;
import fr.vriege.beyondthestar.navigation.coordination.ReservedTrafficResult;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;

/** Transport only; comparison, gain policy and scheduling are native. */
public final class NativePreparedTraffic {
    private NativePreparedTraffic() {}

    public static ReservedTrafficResult compare(
            NativeFunctions functions,
            Reservations owner,
            List<PreparedTrafficAgent> input,
            RetainedQueryPolicy policy,
            TrafficConfig traffic,
            ReservationRecoveryConfig recovery) {
        var agents = List.copyOf(input);
        return NativeResource.borrowAll(functions, List.of(owner, policy), handles -> {
            try (var arena = Arena.ofConfined()) {
                var currentInput = NativePreparedReservations.write(
                        arena,
                        owner,
                        agents.stream().map(PreparedTrafficAgent::current).toList(),
                        recovery);
                var candidateInput = NativePreparedReservations.write(
                        arena,
                        owner,
                        agents.stream().map(PreparedTrafficAgent::candidate).toList(),
                        recovery);
                var inputArray = arena.allocate(
                        Math.multiplyExact((long) agents.size(), NativeAbi.PreparedTrafficAgent.SIZE), 8);
                for (int i = 0; i < agents.size(); ++i) {
                    var agent = agents.get(i);
                    var target = inputArray.asSlice(
                            i * NativeAbi.PreparedTrafficAgent.SIZE, NativeAbi.PreparedTrafficAgent.SIZE);
                    target.set(
                            ADDRESS,
                            NativeAbi.PreparedTrafficAgent.CURRENT,
                            currentInput.asSlice(i * NativeAbi.PreparedReservation.SIZE));
                    target.set(
                            ADDRESS,
                            NativeAbi.PreparedTrafficAgent.CANDIDATE,
                            candidateInput.asSlice(i * NativeAbi.PreparedReservation.SIZE));
                    target.set(
                            ADDRESS,
                            NativeAbi.PreparedTrafficAgent.CURRENT_STAMPS,
                            stamps(arena, agent.currentStamps()));
                    target.set(
                            JAVA_LONG,
                            NativeAbi.PreparedTrafficAgent.CURRENT_STAMP_COUNT,
                            agent.currentStamps().size());
                    target.set(
                            ADDRESS,
                            NativeAbi.PreparedTrafficAgent.CANDIDATE_STAMPS,
                            stamps(arena, agent.candidateStamps()));
                    target.set(
                            JAVA_LONG,
                            NativeAbi.PreparedTrafficAgent.CANDIDATE_STAMP_COUNT,
                            agent.candidateStamps().size());
                    target.set(JAVA_FLOAT, NativeAbi.PreparedTrafficAgent.MAXIMUM_SPEED, agent.maximumSpeed());
                    NativeGeometry.writeVec3(
                            target, NativeAbi.PreparedTrafficAgent.CURRENT_DESTINATION, agent.currentDestination());
                    NativeGeometry.writeVec3(
                            target, NativeAbi.PreparedTrafficAgent.CANDIDATE_DESTINATION, agent.candidateDestination());
                }
                var current = NativeReservationRecovery.allocate(arena, agents.size(), recovery);
                var candidate = NativeReservationRecovery.allocate(arena, agents.size(), recovery);
                var info = NativeStructures.structure(arena, NativeAbi.TrafficInfo.SIZE);
                return NativeReservationCbs.borrow(
                        functions,
                        recovery,
                        () -> {
                            functions
                                    .reservation()
                                    .reservationsComparePrepared(
                                            handles.get(0),
                                            inputArray,
                                            agents.size(),
                                            handles.get(1),
                                            NativeTraffic.write(arena, traffic),
                                            current.settings(),
                                            NativeReservationRecovery.descriptor(arena, current, agents.size()),
                                            NativeReservationRecovery.descriptor(arena, candidate, agents.size()),
                                            info);
                            return new ReservedTrafficResult(
                                    NativeTraffic.read(info),
                                    NativeReservationRecovery.read(current, agents.size()),
                                    NativeReservationRecovery.read(candidate, agents.size()));
                        },
                        current,
                        candidate);
            }
        });
    }

    static MemorySegment stamps(Arena arena, List<TrajectoryConstraintStamp> stamps) {
        var result =
                arena.allocate(Math.multiplyExact((long) stamps.size(), NativeAbi.Size.TRAJECTORY_CONSTRAINT_STAMP), 8);
        for (int i = 0; i < stamps.size(); ++i) {
            var target = result.asSlice(i * NativeAbi.Size.TRAJECTORY_CONSTRAINT_STAMP);
            var stamp = stamps.get(i);
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.DOMAIN, stamp.domain());
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.SOURCE, stamp.source());
            target.set(JAVA_LONG, NativeAbi.CollisionStamp.REVISION, stamp.revision());
        }
        return result;
    }
}
