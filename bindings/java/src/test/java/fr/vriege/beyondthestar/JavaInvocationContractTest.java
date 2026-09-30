package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.internal.framework.invocation.NativeDowncalls;
import java.lang.invoke.MethodHandles;

/** Failure ownership at the shared invocation boundary, without loading native code. */
final class JavaInvocationContractTest {
    private JavaInvocationContractTest() {}

    static void run() {
        RuntimeException runtime = new IllegalArgumentException("host callback");
        Error error = new AssertionError("host assertion");
        Exception checked = new Exception("checked callback");
        require(failure(runtime) == runtime, "runtime exception identity");
        require(failure(error) == error, "error identity");
        Throwable wrapped = failure(checked);
        require(wrapped instanceof IllegalStateException && wrapped.getCause() == checked, "checked cause retained");
        require(NativeDowncalls.intCall(MethodHandles.constant(int.class, 17)) == 17, "integer return");
        require(
                NativeDowncalls.longCall(MethodHandles.constant(long.class, Long.MAX_VALUE)) == Long.MAX_VALUE,
                "long return is not narrowed");
    }

    private static Throwable failure(Throwable expected) {
        var method = MethodHandles.throwException(int.class, Throwable.class);
        try {
            NativeDowncalls.intCall(method, expected);
        } catch (Throwable actual) {
            return actual;
        }
        throw new AssertionError("invocation swallowed failure");
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
