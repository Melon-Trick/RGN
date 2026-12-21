// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.mission;

import java.lang.annotation.Native;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.ExecutionValues;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.mission.MissionAction.Id;
import rgn.mission.MissionAction.Receipt;
import rgn.mission.MissionAction.Ticket;
import rgn.mission.MissionEvent;
import rgn.mission.MissionFact;
import rgn.mission.MissionInstance.PostStatus;
import rgn.mission.MissionInstance.Step;
import rgn.mission.MissionStatus;
import rgn.mission.Robot;
import rgn.mission.RobotRegional;
import rgn.mission.RobotHost;
import rgn.mission.StateMachine;
import rgn.mission.StateMachine.StateId;
import rgn.movement.Observation;
import rgn.navigation.NavigationFrame;
import rgn.navigation.execution.MovementExecution.Proposal;
import rgn.support.Revision;

public final class NativeRobot extends NativeRobotPeer implements Robot {
    @Native private static final int RECEIVE = 0, CANCEL = 1, RESUME = 2;

    record NavigationValue(Ticket ticket, Optional<Planning> planning,
                           Optional<NativeExecution.Snapshot> execution,
                           Optional<Revision> configuration, boolean stopping,
                           boolean awaitingMissionReceipt, Optional<RobotRegional.Progress> regional,
                           Optional<NavigationFrame> frame) {
        Navigation publicValue() {
            return new Navigation(ticket, planning, execution.map(ExecutionValues::report),
                                  configuration, stopping, awaitingMissionReceipt, regional, frame);
        }
    }
    record MovementValue(MissionStatus status, NativeExecution.Result result) {
        MovementProposal proposal() {
            return new MovementProposal(status, result.execution().map(v ->
                new Proposal(ExecutionValues.report(v), result.command().map(ExecutionValues::command))),
                result.failure());
        }
        MovementUpdate update() {
            return new MovementUpdate(status, result.execution().map(ExecutionValues::report),
                                      result.failure());
        }
    }

    private NativeRobot(long handle) { super(handle); }

    @Override public StateId state() { return call(NativeRobot::stateValue); }
    @Override
    public PostStatus post(MissionEvent event, long work) {
        requireWork(work);
        Objects.requireNonNull(event);
        return call(handle -> postValue(handle, event, work));
    }
    @Override
    public MissionFact.Reading fact(MissionFact.Id id, long work) {
        requireWork(work);
        Objects.requireNonNull(id);
        return call(handle -> factValue(handle, id.value(), work));
    }
    @Override
    public MissionStatus setFact(MissionFact.Write write, long work) {
        requireWork(work);
        Objects.requireNonNull(write);
        return call(handle -> setFactValue(handle, write, work));
    }
    @Override
    public Step advance(long timeNanos, long work) {
        requireWork(work);
        return call(handle -> advanceValue(handle, timeNanos, work));
    }
    @Override
    public ActionPoll nextAction(long work) {
        requireWork(work);
        return call(handle -> nextActionValue(handle, work));
    }

    private MissionStatus change(int operation, Receipt receipt, long work) {
        requireWork(work);
        return call(handle -> changeValue(handle, operation, receipt, work));
    }
    @Override public MissionStatus receiveAction(Receipt receipt, long work) {
        return change(RECEIVE, Objects.requireNonNull(receipt), work);
    }
    @Override public MissionStatus cancelAction(long work) { return change(CANCEL, null, work); }
    @Override public MissionStatus resumeAction(long work) { return change(RESUME, null, work); }

    @Override
    public MovementProposal proposeMovement(Observation observation, double step, long work,
                                            Optional<Avoidance> avoidance) {
        requireWork(work);
        Objects.requireNonNull(observation);
        Objects.requireNonNull(avoidance);
        return call(handle -> proposeValue(handle, observation, step, work, neighbors(avoidance),
                                           avoidance.map(Avoidance::maximumInputBytes).orElse(0L)).proposal());
    }
    static NativeAvoidance.Independent neighbors(Optional<Avoidance> avoidance) {
        var input = avoidance.orElse(null);
        return input == null ? null :
            new NativeAvoidance.Independent(NativePopulation.nativeValue(input.population()),
                input.selfIndex(), input.selfHullCoversPhase(), input.plane().map(v ->
                    new NativeAvoidance.VelocityPlane(v.normal(), v.offset(), v.maximumResidual())));
    }
    @Override protected void destroy(long handle) { destroyValue(handle); }

    static native Open open(long owner, long body, StateMachine mission, NativeProfile profile,
                            NativeContext context, NativeRobotBuilder.Regional regional,
                            RobotHost host, long movement, Id[] actions, Limits limits, long work, long startNanos);
    private static native StateId stateValue(long handle);
    private static native PostStatus postValue(long handle, MissionEvent event, long work);
    private static native MissionFact.Reading factValue(long handle, long id, long work);
    private static native MissionStatus setFactValue(long handle, MissionFact.Write write, long work);
    private static native Step advanceValue(long handle, long timeNanos, long work);
    private static native ActionPoll nextActionValue(long handle, long work);
    private static native MissionStatus changeValue(long handle, int operation, Receipt receipt, long work);
    private static native MovementValue proposeValue(long handle, Observation observation,
                                                      double step, long work,
                                                      NativeAvoidance.Independent avoidance,
                                                      long maximumInputBytes);
    private static native void destroyValue(long handle);
}
