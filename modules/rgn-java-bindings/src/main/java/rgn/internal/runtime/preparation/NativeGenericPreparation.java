// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.preparation;

import java.util.ArrayList;
import java.util.Optional;
import rgn.internal.ffm.RgnMovementSequenceInput;
import rgn.internal.ffm.RgnMovementSequencePhase;
import rgn.internal.ffm.RgnMovementSequenceReport;
import rgn.internal.ffm.RgnPlanReport;
import rgn.internal.ffm.RgnPhase;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnGroundHost;
import rgn.internal.runtime.movement.NativeMovementModel;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.context.ContextWire.Payload;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.preparation.GenericPreparationWire;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementValidator;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.MovementPreparation.Request;
import rgn.movement.preparation.MovementPreparation.Report;
import rgn.movement.preparation.MovementPreparation.Result;
import rgn.movement.preparation.MovementPreparation.Statistics;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;

/** Composes native owners only; no sequence generator or motion calculation. */
public final class NativeGenericPreparation {
    private NativeGenericPreparation() {}
    private static Report unavailable(Request request, Status status, long wireBytes) {
        return new Report(status, request.request(), MovementStatus.UNAVAILABLE,
                          MovementRefusal.NONE, new Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0),
                          Optional.empty(), wireBytes);
    }
    public static Result prepare(Request request, MovementValidator validator) {
        var limits = request.limits();
        int count = request.phases().size();
        long minimum = RgnMovementSequenceInput.sizeof() + RgnMovementSequenceReport.sizeof() +
                       ADDRESS.byteSize() + RgnPlanReport.sizeof() + RgnPhase.sizeof() +
                       (long)count * RgnMovementSequencePhase.sizeof();
        if (count > limits.maximumPhases() || minimum > limits.maximumWireBytes())
            return new Result(unavailable(request, Status.MEMORY_LIMIT, 0), Optional.empty(),
                              Optional.empty());
        // P bounded phase references and roots: O(P) temporary Java metadata,
        // O(P) retained root slots; native model storage and VM metadata excluded.
        var phases = new ArrayList<MovementPreparation.Phase>(count);
        for (var phase : request.phases()) {
            if (phases.size() == count)
                throw new IllegalArgumentException("Phase list changed");
            phases.add(phase);
        }
        if (phases.size() != count)
            throw new IllegalArgumentException("Phase list changed");
        var roots = new HostMovementModel[count];
        var callbacks = new HostCallbacks();
        var facts = new Report[1];
        var used = new long[1];
        try {
            var plan =
                NativePlan.open(false, roots, callbacks, (call, lifetime, host, output, report) -> {
                    var wire = new Payload(call, limits.maximumWireBytes());
                    try {
                        wire.charge(ADDRESS.byteSize() + RgnPlanReport.sizeof() +
                                    RgnPhase.sizeof());
                        var input = GenericPreparationWire.input(wire, request);
                        var nativeReport = RgnMovementSequenceReport.allocate(wire);
                        var encoded = RgnMovementSequencePhase.allocateArray(count, wire);
                        for (int i = 0; i < count; ++i) {
                            var phase = phases.get(i);
                            try (var model = NativeMovementModel.borrow(phase.model())) {
                                GenericPreparationWire.phase(
                                    RgnMovementSequencePhase.asSlice(encoded, i), phase,
                                    model.handle());
                                roots[i] = model.root();
                            }
                        }
                        var endpoints = GenericPreparationWire.endpoints(
                            wire, lifetime, host, request.endpoints(),
                            limits.maximumCallbackWireBytes());
                        RgnMovementSequenceInput.pose(
                            input, GenericPreparationWire.pose(wire, lifetime, host, request));
                        wire.charge(RgnGroundHost.sizeof());
                        var validation = host.preparationHost(call, validator, lifetime);
                        var status = NativeStatus.decode(RgnNative.rgnPrepareMovementSequence(
                            input, encoded, count, validation, endpoints, output, nativeReport));
                        facts[0] = GenericPreparationWire.report(status, nativeReport, wire.used());
                        GenericPreparationWire.planReport(report, facts[0]);
                        return NativeStatus.encode(status);
                    } finally {
                        used[0] = wire.used();
                    }
                });
            return new Result(facts[0], Optional.of(plan), Optional.empty());
        } catch (PlanningException error) {
            var report = facts[0] == null ? unavailable(request, error.report().status(), used[0])
                                          : facts[0];
            return new Result(report, Optional.empty(), Optional.ofNullable(error.getCause()));
        }
    }
}
