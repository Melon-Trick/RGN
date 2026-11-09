// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

import java.util.Optional;
import rgn.support.Revision;

/** Host-observed physical state at a versioned world/time; grants no movement authority. */
public record Observation(
    long body, Revision source, long version, double time, State state, Optional<Revision> owner) {}
