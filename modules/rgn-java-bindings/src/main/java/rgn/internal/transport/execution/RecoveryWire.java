// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.execution;

import java.lang.foreign.MemorySegment;
import java.util.Optional;
import rgn.internal.ffm.RgnExecutionRecoveryReport;
import rgn.internal.ffm.RgnNavigationRecovery;
import rgn.internal.ffm.RgnNative;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.execution.NavigationRecovery.Continuation;
import rgn.navigation.execution.NavigationRecovery.Action;
import rgn.navigation.execution.NavigationRecovery.DeviationLimits;

/** Fixed-size data conversion only; the native execution owns recovery decisions. */
public final class RecoveryWire {
    private RecoveryWire() {}
    private static int continuation(Continuation value) {
        return switch (value) {
            case STOP -> RgnNative.rgnRecoveryStop();
            case REPLAN -> RgnNative.rgnRecoveryReplan();
            case WAIT_FOR_OBSERVATION -> RgnNative.rgnRecoveryWaitForObservation();
        };
    }
    private static Continuation continuation(int value) {
        if (value == RgnNative.rgnRecoveryStop())
            return Continuation.STOP;
        if (value == RgnNative.rgnRecoveryReplan())
            return Continuation.REPLAN;
        if (value == RgnNative.rgnRecoveryWaitForObservation())
            return Continuation.WAIT_FOR_OBSERVATION;
        throw new LinkageError("Unknown native recovery continuation: " + value);
    }
    public static void write(MemorySegment output, NavigationRecovery value) {
        RgnNavigationRecovery.afterDeviation(output, continuation(value.afterDeviation()));
        RgnNavigationRecovery.afterStaleInput(output, continuation(value.afterStaleInput()));
        RgnNavigationRecovery.rejoinDuringPhase(output, value.rejoinDuringPhase() ? 1 : 0);
        value.rejoin().ifPresent(limits -> {
            RgnNavigationRecovery.hasRejoin(output, 1);
            RgnNavigationRecovery.maximumPositionError(output, limits.maximumPositionError());
            RgnNavigationRecovery.maximumVelocityError(output, limits.maximumVelocityError());
        });
    }
    public static NavigationRecovery read(MemorySegment input) {
        return new NavigationRecovery(RgnNavigationRecovery.hasRejoin(input) == 0
                                          ? Optional.empty()
                                          : Optional.of(new DeviationLimits(
                                                RgnNavigationRecovery.maximumPositionError(input),
                                                RgnNavigationRecovery.maximumVelocityError(input))),
                                      continuation(RgnNavigationRecovery.afterDeviation(input)),
                                      continuation(RgnNavigationRecovery.afterStaleInput(input)),
                                      RgnNavigationRecovery.rejoinDuringPhase(input) != 0);
    }
    public static Optional<NavigationRecovery.Report> report(MemorySegment input) {
        if (RgnExecutionRecoveryReport.present(input) == 0)
            return Optional.empty();
        int value = RgnExecutionRecoveryReport.action(input);
        Action action;
        if (value == RgnNative.rgnRecoveryRejoinPath())
            action = Action.REJOIN_PATH;
        else if (value == RgnNative.rgnRecoveryActionStop())
            action = Action.STOP;
        else if (value == RgnNative.rgnRecoveryStopThenReplan())
            action = Action.STOP_THEN_REPLAN;
        else if (value == RgnNative.rgnRecoveryActionWaitForObservation())
            action = Action.WAIT_FOR_OBSERVATION;
        else
            throw new LinkageError("Unknown native recovery action: " + value);
        return Optional.of(new NavigationRecovery.Report(
            action, RgnExecutionRecoveryReport.stopObserved(input) != 0));
    }
}
