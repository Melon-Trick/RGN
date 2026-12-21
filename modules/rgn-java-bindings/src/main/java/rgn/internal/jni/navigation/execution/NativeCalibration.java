// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.execution;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.execution.MovementCalibration;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.Event;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.References;
import rgn.support.Revision;

public final class NativeCalibration extends NativeOwner implements MovementCalibration {
    private NativeCalibration(long handle) { super(handle); }

    public static Build open(Domain domain, Revision fit, Settings settings, Mode mode,
                             Limits limits) {
        return openValue(domain, fit, settings, Objects.requireNonNull(mode) == Mode.DETAIL,
                         limits.work(), limits.maximumNativeBytes());
    }
    @Override
    public Status beginValidation(Revision execution) {
        long handle = enter();
        try {
            return validateValue(handle, execution);
        } finally {
            leave();
        }
    }
    @Override
    public Status observe(Revision setup, Command command, References reference, Receipt receipt,
                          Event event, Optional<Timing> timing) {
        long handle = enter();
        try {
            return observeValue(handle, setup, command, reference, ExecutionValues.receipt(receipt),
                                event, timing.orElse(null));
        } finally {
            leave();
        }
    }
    @Override
    public Report report() {
        long handle = enter();
        try {
            return reportValue(handle);
        } finally {
            leave();
        }
    }
    @Override
    public Optional<Detail> detail() {
        long handle = enter();
        try {
            return Optional.ofNullable(detailValue(handle));
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static native Build openValue(Domain domain, Revision fit, Settings settings,
                                          boolean detailed, long work, long bytes);
    private static native Status validateValue(long handle, Revision execution);
    private static native Status observeValue(long handle, Revision setup, Command command,
                                              References reference, NativeExecution.Receipt receipt,
                                              Event event, Timing timing);
    private static native Report reportValue(long handle);
    private static native Detail detailValue(long handle);
    private static native void destroyValue(long handle);
}
