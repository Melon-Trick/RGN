// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

/** Fixed-width mission payload. An absent fact is represented separately from unit. */
public sealed interface MissionValue
    permits MissionValue.Unit, MissionValue.BooleanValue, MissionValue.IntegerValue,
            MissionValue.RealValue {
    enum Kind { UNIT, BOOLEAN, INTEGER, REAL }

    enum Unit implements MissionValue { INSTANCE }
    record BooleanValue(boolean value) implements MissionValue {}
    record IntegerValue(long value) implements MissionValue {}
    /** The native mission accepts only finite real values. */
    record RealValue(double value) implements MissionValue {}

    static MissionValue unit() { return Unit.INSTANCE; }
    static MissionValue bool(boolean value) { return new BooleanValue(value); }
    static MissionValue integer(long value) { return new IntegerValue(value); }
    static MissionValue real(double value) { return new RealValue(value); }
}
