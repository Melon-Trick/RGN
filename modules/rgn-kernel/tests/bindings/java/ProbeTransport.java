// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.probe;

import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SymbolLookup;
import java.lang.invoke.MethodHandle;
import java.lang.invoke.MethodHandles;
import rgn.probe.generated.RgnProbeValidate;
import rgn.probe.generated.probe_h;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

enum ProbeTransport {
    GENERATED, HAND, JNI;

    @FunctionalInterface
    interface Operation {
        int invoke(ProbeBuffers buffers, int count);
    }

    // An FFM upcall must return normally. Both transports use the same
    // synchronous exception policy, and keep the original Throwable in Java.
    static final class Validator implements JniProbe.Callback {
        private final JniProbe.Callback target;
        private Throwable failure;

        Validator(JniProbe.Callback target) {
            this.target = target;
        }

        @Override
        public int invoke(long body, double minimum, double maximum) {
            if (failure != null) {
                return -1;
            }
            try {
                return target.invoke(body, minimum, maximum);
            } catch (Throwable error) {
                failure = error;
                return -1;
            }
        }

        Throwable failure() {
            return failure;
        }

        public int upcall(MemorySegment context, long body, double minimum, double maximum) {
            return invoke(body, minimum, maximum);
        }
    }

    Operation bind(Validator callback, Arena arena) {
        Operation transport = switch (this) {
            case JNI -> (buffers, count) -> JniProbe.prepare(buffers.jniInputs(),
                buffers.jniOutputs(), count, callback);
            case GENERATED -> {
                var stub = callback == null ? MemorySegment.NULL
                    : RgnProbeValidate.allocate(callback::upcall, arena);
                yield (buffers, count) -> probe_h.rgnProbePrepare(buffers.inputs(),
                    buffers.outputs(), count, stub, MemorySegment.NULL);
            }
            case HAND -> {
                var stub = callback == null ? MemorySegment.NULL : Hand.stub(callback, arena);
                yield (buffers, count) -> Hand.invoke(buffers, count, stub);
            }
        };
        return (buffers, count) -> {
            requireOwner(buffers.inputs());
            requireOwner(buffers.outputs());
            if (count < 0 || count > buffers.inputs().byteSize() / ProbeBuffers.INPUT_BYTES
                || count > buffers.outputs().byteSize() / ProbeBuffers.OUTPUT_BYTES) {
                return -1;
            }
            return transport.invoke(buffers, count);
        };
    }

    private static void requireOwner(MemorySegment segment) {
        // All probe buffers are confined. JNI receives only the address,
        // so keep the owner and lifetime checks in the common Java wrapper.
        if (!segment.scope().isAlive()) {
            throw new IllegalStateException("Closed probe buffer");
        }
        if (!segment.isAccessibleBy(Thread.currentThread())) {
            throw new WrongThreadException("Probe buffer belongs to another thread");
        }
    }

    private static final class Hand {
        private static final Linker LINKER = Linker.nativeLinker();
        private static final FunctionDescriptor VALIDATE =
            FunctionDescriptor.of(JAVA_INT, ADDRESS, JAVA_LONG, JAVA_DOUBLE, JAVA_DOUBLE);
        private static final MethodHandle PREPARE = LINKER.downcallHandle(
            SymbolLookup.loaderLookup().findOrThrow("rgnProbePrepare"),
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, JAVA_INT, ADDRESS, ADDRESS));

        private Hand() {}

        static MemorySegment stub(Validator callback, Arena arena) {
            try {
                var method = MethodHandles.lookup().findVirtual(Validator.class, "upcall",
                    VALIDATE.toMethodType()).bindTo(callback);
                return LINKER.upcallStub(method, VALIDATE, arena);
            } catch (ReflectiveOperationException error) {
                throw new IllegalStateException(error);
            }
        }

        static int invoke(ProbeBuffers buffers, int count, MemorySegment stub) {
            try {
                return (int) PREPARE.invokeExact(buffers.inputs(), buffers.outputs(), count, stub,
                    MemorySegment.NULL);
            } catch (Error | RuntimeException error) {
                throw error;
            } catch (Throwable error) {
                throw new IllegalStateException(error);
            }
        }
    }
}
