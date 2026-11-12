// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.movement;

/** Native movement refusal, shared by preparation and trajectory checks. */
public enum MovementRefusal {
    NONE,
    DURATION,
    RANGE,
    VELOCITY,
    ACCELERATION,
    LAUNCH,
    LANDING,
    SUPPORT,
    COLLISION,
    CAPABILITY,
    COVERAGE,
    ENDPOINT
}
