// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementPreparation.Request;
import rgn.movement.preparation.MovementPreparation.Result;
import rgn.movement.preparation.MovementPreparation.Report;
import rgn.movement.preparation.MovementPreparation.Statistics;
import rgn.navigation.context.AgentPlanRequest;
import rgn.support.Status;

/** Typed declaration acquisition over the common native plan/sequence/execution owners. */
public final class NativePreparation {
    private NativePreparation() {}
    record Phase(NativeModel model, MovementPreparation.Target target, double duration) {}
    record Build(Report report, Optional<NativePlan> plan, Optional<Throwable> cause) {}
    public static SequenceControls controls() { return controlsValue(); }
    private static Result refused(Request input, Status status) {
        return new Result(
            new Report(status, input.request(), MovementStatus.UNAVAILABLE, MovementRefusal.NONE,
                       new Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0), Optional.empty(), 0),
            Optional.empty(), Optional.empty());
    }
    public static Result prepare(Request input, MovementValidator validator) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(validator);
        if (NativeRawQuery.ownerCallActive())
            return refused(input, Status.REENTRANT);
        var controls = controls();
        var limits = input.limits();
        int count = input.phases().size();
        if (count < 0)
            return refused(input, Status.INVALID);
        if (count > limits.maximumPhases() || controls.inputBytes() > limits.maximumWireBytes() ||
            count > (limits.maximumWireBytes() - controls.inputBytes()) / controls.phaseBytes())
            return refused(input, Status.MEMORY_LIMIT);
        // P phase descriptors: O(P) bounded reference capture, no input.toArray,
        // model cloning, sequence calculation or native budget renewal. Native
        // conversion/preparation and VM/allocator metadata are separate costs.
        var phases = new ArrayList<Phase>(count);
        for (int index = 0; index < count; ++index) {
            var phase = Objects.requireNonNull(input.phases().get(index));
            phases.add(
                new Phase(NativeModel.require(phase.model()), phase.target(), phase.duration()));
        }
        if (input.phases().size() != count)
            throw new IllegalStateException("Preparation input changed during capture");
        var world = RequestWorld.create(
            new AgentPlanRequest.World(input.world(), input.gravity(), validator, Optional.empty(),
                                       Optional.ofNullable(input.pose())));
        var built = prepareValue(input, phases, world,
                                 controls.inputBytes() + count * controls.phaseBytes());
        boolean published = false;
        try {
            var result = new Result(built.report(),
                                    built.plan().map(peer -> BoundPlan.adopt(peer, built.report())),
                                    built.cause());
            published = true;
            return result;
        } finally {
            if (!published)
                built.plan().ifPresent(NativePlan::close);
        }
    }
    private static native SequenceControls controlsValue();
    private static native Build prepareValue(Request input, List<Phase> phases, MovementWorld world,
                                             long wireBytes);
}
