// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.movement;

import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.movement.preparation.MovementEndpointQueries;
import rgn.support.Revision;

/** Endpoint values only; the C++ sequence builder selects and validates the phases. */
public final class NativePreparationCallbacks extends NativeCallback {
    private NativePreparationCallbacks() {}
    private static Revision revision(MovementEndpointQueries queries) {
        return Objects.requireNonNull(queries.revision());
    }
    private static MovementEndpointQueries.Result resolve(MovementEndpointQueries queries, long id,
                                                          MovementEndpointQueries.Context input,
                                                          long token) {
        try (var context = NativeQueryContext.open(token)) {
            return Objects.requireNonNull(queries.resolve(id, input, context));
        }
    }
}
