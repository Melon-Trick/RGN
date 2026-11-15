// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.movement.MovementDescription;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.movement.preparation.MovementSequenceRequest;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Compatibility declarations only; model construction and physical preparation stay C++. */
public final class NativeDeclaredPreparation {
    private NativeDeclaredPreparation() {}
    record Cubic(Revision revision, MovementDescription description) {}
    public static DeclaredControls controls() { return controlsValue(); }
    private static PlanningException failure(Status status) {
        return new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0), null);
    }
    private static long charge(long remaining, long count, long width) {
        if (count > remaining / width)
            throw failure(Status.MEMORY_LIMIT);
        return remaining - count * width;
    }
    public static NavigationPlan prepare(MovementSequenceRequest input,
                                         MovementValidator validator) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(validator);
        Objects.requireNonNull(input.limits());
        if (NativeRawQuery.ownerCallActive())
            throw failure(Status.REENTRANT);
        var limits = input.limits();
        var controls = controls();
        int cubic = input.moves().size(), sampled = input.sampledMoves().size(),
            phases = input.phases().size();
        if (cubic < 0 || sampled < 0 || phases < 0)
            throw failure(Status.INVALID);
        if ((long)cubic + sampled > limits.movementChoices() || phases > limits.sequencePhases())
            throw failure(Status.MEMORY_LIMIT);
        long available = limits.inputBytes();
        available = charge(available, cubic, controls.cubicBytes());
        available = charge(available, sampled, controls.sampledBytes());
        charge(available, phases, controls.phaseBytes());
        // M compatibility descriptions: O(M) bounded value/reference capture,
        // no input.toArray, model peer, native grant or physics. Trace allowances
        // and steps are admitted by the native converter before their allocation.
        var models = new ArrayList<Cubic>(cubic);
        for (int index = 0; index < cubic; ++index) {
            var value = Objects.requireNonNull(input.moves().get(index));
            models.add(
                new Cubic(value.model(), MovementValues.description(value, OptionalDouble.empty(),
                                                                    false, Optional.empty())));
        }
        if (input.moves().size() != cubic)
            throw new IllegalStateException("Declared models changed during capture");
        var world = RequestWorld.create(
            new AgentPlanRequest.World(input.world(), input.gravity(), validator));
        var built = prepareValue(input, models, world);
        if (built.plan().isEmpty()) {
            var status = built.report().status();
            // The declared compatibility terminal distinguishes body collisions;
            // preserve the native refusal without overriding callback/quota errors.
            if (status == Status.REFUSED &&
                built.report().problem().refusal() == MovementRefusal.COLLISION)
                status = Status.COLLISION;
            throw new PlanningException(
                new NavigationPlan.Report(status, built.report().work(), 0, 0, 0),
                built.report().failure().orElse(null));
        }
        var peer = built.plan().orElseThrow();
        boolean published = false;
        try {
            var plan = BoundPlan.adopt(peer);
            published = true;
            return plan;
        } finally {
            if (!published)
                peer.close();
        }
    }
    private static native DeclaredControls controlsValue();
    private static native NativePlan.Build prepareValue(MovementSequenceRequest input,
                                                        List<Cubic> models, MovementWorld world);
}
