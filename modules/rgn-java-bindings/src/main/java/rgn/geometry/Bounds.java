// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry;

/** Axis-aligned bounds supplied by the owning geometry contract. */
public record Bounds(Vec3 minimum, Vec3 maximum) {}
