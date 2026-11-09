// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement.preparation;

import java.io.IOException;
import java.nio.file.Path;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.preparation.NativeMovementPreparation;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan;
import rgn.navigation.search.SampledSearchRequest;

/** Domain-independent host preparation; the returned plans own their native resources. */
public interface MovementPreparation {
    /** Uses the shared loader and one stateless native implementation, without a work budget. */
    static MovementPreparation load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new NativeMovementPreparation();
    }

    /** Search a finite host graph without constructing or sampling a mesh. */
    NavigationPlan open(SampledSearchRequest request, MovementValidator validator);

    /** Prepare a host-described sequence without route search or mesh sampling. */
    NavigationPlan prepare(MovementSequenceRequest request, MovementValidator host);
}
