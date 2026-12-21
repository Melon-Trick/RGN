// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.execution;

import java.util.Optional;
import java.util.OptionalDouble;
import rgn.internal.jni.navigation.execution.NativeCalibration;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.References;
import rgn.support.Revision;

/** Passive, owner-thread measurements. Never submits a command or modifies a profile. */
public interface MovementCalibration extends AutoCloseable {
    enum Status {
        ACCEPTED,
        INVALID_SETTINGS,
        INVALID_INPUT,
        WRONG_DOMAIN,
        UNCONFIRMED,
        MISSING_OBSERVATION,
        OUT_OF_ORDER,
        CLOCK_MISMATCH,
        NUMERIC_RANGE,
        WORK_LIMIT,
        PAIR_LIMIT,
        MEMORY_LIMIT
    }
    enum Confidence { UNAVAILABLE, INSUFFICIENT, UNVERIFIED, OUTSIDE_RANGE, REJECTED, VALIDATED }
    enum Mode { AGGREGATE, DETAIL }
    record Domain(long body, Revision world, Revision model, Revision setup) {}
    record Tolerances(double response, double braking, double drift, double latency) {}
    record Settings(long maximumPairs, long minimumFit, long minimumValidation,
                    double minimumVelocityChange, double minimumTravel, double maximumDurationError,
                    Tolerances maximumAbsoluteError) {}
    record Timing(double dispatched, double applied) {}
    record Limits(long work, long maximumNativeBytes) {}
    record Range(double minimum, double maximum) {}
    record Estimate(long fitted, long checked, long outside, Range speed, Range duration,
                    Range magnitude, Range values, double mean, double meanAbsoluteError,
                    double maximumAbsoluteError, Confidence confidence) {}
    record
        Report(Revision fit, Optional<Revision> validation, long pairs, long work, long nativeBytes,
               Estimate response, Estimate braking, Estimate drift, Estimate latency) {}
    record Detail(OptionalDouble response, OptionalDouble braking, OptionalDouble drift,
                  OptionalDouble latency) {}
    record Build(Status status, Optional<MovementCalibration> calibration) {}

    static Build open(Domain domain, Revision fit, Settings settings, Mode mode, Limits limits) {
        return NativeCalibration.open(domain, fit, settings, mode, limits);
    }
    /** Freeze the fitted values and score observations of another execution. */
    Status beginValidation(Revision execution);
    /** Pass the references captured before applying this command and its actual acknowledgement. */
    Status observe(Revision setup, Command command, References reference, Receipt receipt,
                   Event event, Optional<Timing> timing);
    Report report();
    /** Only the last accepted observation in DETAIL mode. Cleared on rejection. */
    Optional<Detail> detail();
    @Override void close();
}
