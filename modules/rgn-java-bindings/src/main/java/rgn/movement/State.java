// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.OptionalLong;
import rgn.geometry.Vec3;

/** Observed or predicted physical values; no movement authority is retained. */
public record State(Vec3 position, Vec3 velocity, OptionalLong support, long hostState) {}
