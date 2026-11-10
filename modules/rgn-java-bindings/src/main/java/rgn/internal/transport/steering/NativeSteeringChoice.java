// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.steering;

import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnSteeringChoice;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;

/** Structural variant adapter only. Owners and scoped pins stay with the existing family. */
public final class NativeSteeringChoice {
    private NativeSteeringChoice() {}
    public static SteeringChoice share(SteeringChoice choice, long wireBytes) {
        return switch (choice) {
            case SteeringRecipe recipe -> NativeSteeringRecipe.share(recipe, wireBytes);
            case SteeringProgram program -> {
                if (!(program instanceof NativeSteeringProgram owned))
                    throw new IllegalArgumentException("An RGN-built steering program is required");
                yield owned.share(wireBytes);
            }
        };
    }
    public static Borrow borrowOptional(SteeringChoice choice) {
        return choice == null ? null : new Borrow(choice);
    }
    /** O(1) fixed adapter, no native owner/payload allocation or persistent pin. */
    public static final class Borrow implements AutoCloseable {
        private final NativeSteeringRecipe.Borrow recipe;
        private final NativeSteeringProgram.Borrow program;
        private Borrow(SteeringChoice choice) {
            switch (choice) {
            case SteeringRecipe value -> {
                recipe = NativeSteeringRecipe.borrow(value);
                program = null;
            }
            case SteeringProgram value -> {
                program = NativeSteeringProgram.borrow(value);
                recipe = null;
            }
            }
        }
        public MemorySegment recipeHandle() {
            return recipe == null ? MemorySegment.NULL : recipe.handle();
        }
        public MemorySegment write(SteeringWire wire) {
            var result = RgnSteeringChoice.allocate(wire);
            RgnSteeringChoice.recipe(result, recipeHandle());
            RgnSteeringChoice.program(result,
                                      program == null ? MemorySegment.NULL : program.handle());
            return result;
        }
        @Override
        public void close() {
            if (recipe != null)
                recipe.close();
            if (program != null)
                program.close();
        }
    }
}
