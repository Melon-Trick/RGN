// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import rgn.geometry.Bounds;

/** End-of-tick state and enclosure of the entire reference sweep during that tick. */
public record SampledMovementStep(State terminal, Bounds sweep) {}
