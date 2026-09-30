package fr.vriege.beyondthestar;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;
import java.nio.file.Path;
import java.util.concurrent.atomic.AtomicReference;

/** Real policy upcall failure followed by a native-owned diagnostic result. */
final class JavaQueryOwnershipTest {
    private JavaQueryOwnershipTest() {}

    static void run() {
        BeyondTheStars.loadDefault();
        var runtime = new NativeFunctions(Path.of(System.getProperty("beyondthestars.native.library")));
        var expected = new IllegalArgumentException("host policy failure");
        var result = new AtomicReference<RetainedMemoryBudget>();
        var query = PathQuery.between(
                Vec3.ZERO,
                Vec3.FORWARD,
                q -> q.customPolicy(c -> {
                    throw expected;
                }));
        try {
            NativeQueries.execute(runtime, query, (request, arena) -> {
                var context = NativeStructures.structure(arena, NativeAbi.QueryPolicyContext.SIZE);
                context.set(JAVA_LONG, NativeAbi.QueryPolicyContext.DOMAIN, NavigationDomains.VOLUME);
                context.set(JAVA_FLOAT, NativeAbi.QueryPolicyContext.DEFAULT_VALUE, 1);
                var evaluation = arena.allocate(JAVA_FLOAT);
                runtime.policy()
                        .queryPolicyEvaluate(
                                request.get(ADDRESS, NativeAbi.PathQuery.CUSTOM_POLICY), context, evaluation);
                if (!Float.isNaN(evaluation.get(JAVA_FLOAT, 0)))
                    throw new AssertionError("native callback failure did not reject evaluation");
                // Result-bearing native services encode query failure in their owned result.
                var owner =
                        new RetainedMemoryBudget(runtime, runtime.execution().retainedBudgetCreate(4096, arena));
                result.set(owner);
                return owner;
            });
            throw new AssertionError("host exception lost");
        } catch (IllegalStateException failure) {
            if (failure.getCause() != expected) throw new AssertionError("wrong host exception", failure);
            if (result.get() == null || !result.get().isClosed())
                throw new AssertionError("owned result leaked after policy exception");
        } finally {
            if (result.get() != null) result.get().close();
        }
    }
}
