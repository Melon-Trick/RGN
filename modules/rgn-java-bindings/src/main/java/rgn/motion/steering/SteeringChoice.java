// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import java.util.Objects;

/** The native whole-choice alternative. Implementing a branch does not manufacture a native owner. */
public sealed interface SteeringChoice
    extends AutoCloseable permits SteeringRecipe, SteeringProgram {
    sealed interface Inspection permits Recipe, Program {}
    record Recipe(SteeringRecipe.Axes axes) implements Inspection {
        public Recipe {
            Objects.requireNonNull(axes);
        }
    }
    record Program(SteeringProgram.Snapshot snapshot) implements Inspection {
        public Program {
            Objects.requireNonNull(snapshot);
        }
    }
    @Override void close();
}
