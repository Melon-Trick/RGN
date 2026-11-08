// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.transport;

import java.nio.ByteBuffer;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;

/** Fixed-width messages for the opt-in local player probe. */
public final class PlayerWire {
    public static final String NAMESPACE = "rgn";
    public static final String ORDER_PATH = "player_order_v6";
    public static final String APPLIED_PATH = "player_applied_v6";
    public static final String REVOKE_PATH = "player_revoke_v1";
    public static final String ORDER_CHANNEL = NAMESPACE + ":" + ORDER_PATH;
    public static final String APPLIED_CHANNEL = NAMESPACE + ":" + APPLIED_PATH;
    public static final String REVOKE_CHANNEL = NAMESPACE + ":" + REVOKE_PATH;
    public static final int FORWARD = 1;
    public static final int BACKWARD = 2;
    public static final int LEFT = 4;
    public static final int RIGHT = 8;
    public static final int JUMP = 16;
    public static final int DESCEND = 32;
    public static final int ORDER_BYTES = 72;
    public static final int APPLIED_BYTES = 88;
    public static final int REVOKE_BYTES = 24;
    public static final int MAXIMUM_STEPS = 128;
    private static final int RELEASE = 1;
    private static final int ORDER_FLIGHT = 2;
    private static final int ORDER_MODE_STEP_SHIFT = 2;
    private static final int APPLIED_FLIGHT = 64;
    private static final int APPLIED_MODE_CHANGE = 128;

    private PlayerWire() {}

    public enum Mode {
        GROUND, FLIGHT;

        public static Mode observed(boolean flying) { return flying ? FLIGHT : GROUND; }
        Mode opposite() { return this == GROUND ? FLIGHT : GROUND; }
    }

    public record Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw, float pitch,
                        int jumpStep, int driveSteps, boolean release, Mode mode, int modeChangeStep) {
        public Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw) {
            this(owner, sequence, steps, direction, yaw, 0, 0);
        }

        public Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw, float pitch, int jumpStep) {
            this(owner, sequence, steps, direction, yaw, pitch, jumpStep, steps, false);
        }

        public Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw, float pitch,
                     int jumpStep, int driveSteps, boolean release) {
            this(owner, sequence, steps, direction, yaw, pitch, jumpStep, driveSteps, release, Mode.GROUND);
        }

        public Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw, float pitch,
                     int jumpStep, int driveSteps, boolean release, Mode mode) {
            this(owner, sequence, steps, direction, yaw, pitch, jumpStep, driveSteps, release, mode, 0);
        }

        public Order {
            header(owner, sequence, steps);
            if (!validDirection(direction, mode) || mode == Mode.FLIGHT && jumpStep != 0 || !Float.isFinite(yaw)
                || !Float.isFinite(pitch) || Math.abs(pitch) > 90 || jumpStep < 0
                || driveSteps < jumpStep || driveSteps > steps || (release && driveSteps == steps)
                || modeChangeStep < 0 || modeChangeStep > steps
                || (modeChangeStep != 0 && !validModeChange(mode, direction, jumpStep, driveSteps, modeChangeStep))) {
                throw new IllegalArgumentException("Invalid player order");
            }
        }

        public boolean jumpsAt(int step) {
            return jumpStep != 0 && (jumpStep == step || modeChangeStep == step);
        }
        public boolean drivesAt(int step) { return step <= driveSteps; }
        public Mode modeAt(int step) { return endModeAt(step - 1); }
        public Mode endModeAt(int step) {
            return modeChangeStep != 0 && step >= modeChangeStep ? mode.opposite() : mode;
        }

        private static boolean validModeChange(Mode mode, Vec3 direction, int jumpStep, int driveSteps, int change) {
            if (mode == Mode.GROUND) {
                return jumpStep > 0 && jumpStep < change - 1 && driveSteps <= change;
            }
            return direction.y() == -1 && driveSteps == change;
        }
    }

    /** An input application on the client. The server still has to observe the body. */
    public record Applied(Revision owner, long sequence, int step, long tick, int actions,
                          Vec3 velocity, Vec3 displacement, Mode mode, Mode endMode) {
        public Applied(Revision owner, long sequence, int step, long tick, int actions,
                       Vec3 velocity, Vec3 displacement) {
            this(owner, sequence, step, tick, actions, velocity, displacement, Mode.GROUND);
        }

        public Applied(Revision owner, long sequence, int step, long tick, int actions,
                       Vec3 velocity, Vec3 displacement, Mode mode) {
            this(owner, sequence, step, tick, actions, velocity, displacement, mode, mode);
        }

        public Applied {
            header(owner, sequence, step);
            if (tick <= 0 || mode == null || endMode == null || !validActions(actions, mode)
                || (mode != endMode && (actions & (mode == Mode.GROUND ? JUMP : DESCEND)) == 0)
                || !finite(velocity) || !finite(displacement)) {
                throw new IllegalArgumentException("Invalid client application");
            }
        }
    }

    public record Revoke(Revision owner, long sequence) {
        public Revoke {
            if (owner == null || owner.identity() == 0 || owner.revision() == 0 || sequence <= 0) {
                throw new IllegalArgumentException("Invalid player revocation");
            }
        }
    }

    public static byte[] encode(Order order) {
        var direction = order.direction();
        return writeHeader(ORDER_BYTES, order.owner(), order.sequence(), order.steps())
            .putDouble(direction.x()).putDouble(direction.y()).putDouble(direction.z())
            .putFloat(order.yaw()).putFloat(order.pitch()).putInt(order.jumpStep())
            .putInt(order.driveSteps()).putInt((order.release() ? RELEASE : 0)
                | (order.mode() == Mode.FLIGHT ? ORDER_FLIGHT : 0)
                | (order.modeChangeStep() << ORDER_MODE_STEP_SHIFT)).array();
    }

    public static byte[] encode(Applied applied) {
        return writeHeader(APPLIED_BYTES, applied.owner(), applied.sequence(), applied.step())
            .putLong(applied.tick()).putInt(applied.actions() | (applied.mode() == Mode.FLIGHT ? APPLIED_FLIGHT : 0)
                | (applied.mode() != applied.endMode() ? APPLIED_MODE_CHANGE : 0))
            .putDouble(applied.velocity().x())
            .putDouble(applied.velocity().y()).putDouble(applied.velocity().z())
            .putDouble(applied.displacement().x()).putDouble(applied.displacement().y())
            .putDouble(applied.displacement().z()).array();
    }

    public static byte[] encode(Revoke revoke) {
        return ByteBuffer.allocate(REVOKE_BYTES).putLong(revoke.owner().identity())
            .putLong(revoke.owner().revision()).putLong(revoke.sequence()).array();
    }

    public static Order order(byte[] bytes) {
        var input = read(bytes, ORDER_BYTES);
        var owner = readOwner(input);
        long sequence = input.getLong();
        int steps = input.getInt();
        var direction = new Vec3(input.getDouble(), input.getDouble(), input.getDouble());
        float yaw = input.getFloat(), pitch = input.getFloat();
        int jumpStep = input.getInt(), driveSteps = input.getInt(), flags = input.getInt();
        var mode = Mode.observed((flags & ORDER_FLIGHT) != 0);
        return new Order(owner, sequence, steps, direction, yaw, pitch, jumpStep, driveSteps,
            (flags & RELEASE) != 0, mode, flags >>> ORDER_MODE_STEP_SHIFT);
    }

    public static Applied applied(byte[] bytes) {
        var input = read(bytes, APPLIED_BYTES);
        var owner = readOwner(input);
        long sequence = input.getLong();
        int step = input.getInt();
        long tick = input.getLong();
        int flags = input.getInt();
        var mode = Mode.observed((flags & APPLIED_FLIGHT) != 0);
        return new Applied(owner, sequence, step, tick, flags & ~(APPLIED_FLIGHT | APPLIED_MODE_CHANGE),
            new Vec3(input.getDouble(), input.getDouble(), input.getDouble()),
            new Vec3(input.getDouble(), input.getDouble(), input.getDouble()),
            mode, (flags & APPLIED_MODE_CHANGE) != 0 ? mode.opposite() : mode);
    }

    public static Revoke revoke(byte[] bytes) {
        var input = read(bytes, REVOKE_BYTES);
        return new Revoke(readOwner(input), input.getLong());
    }

    public static int actions(boolean forward, boolean backward, boolean left, boolean right, boolean jump) {
        return actions(forward, backward, left, right, jump, false);
    }

    public static int actions(boolean forward, boolean backward, boolean left, boolean right, boolean jump,
                              boolean descend) {
        return (forward ? FORWARD : 0) | (backward ? BACKWARD : 0)
            | (left ? LEFT : 0) | (right ? RIGHT : 0) | (jump ? JUMP : 0) | (descend ? DESCEND : 0);
    }

    public static boolean validDirection(Vec3 direction, Mode mode) {
        if (mode == null || !finite(direction)) {
            return false;
        }
        double vertical = direction.y();
        return vertical == 0 || mode == Mode.FLIGHT && (vertical == 1 || vertical == -1);
    }

    private static boolean validActions(int actions, Mode mode) {
        int longitudinal = FORWARD | BACKWARD;
        int lateral = LEFT | RIGHT;
        int vertical = mode == Mode.FLIGHT ? JUMP | DESCEND : JUMP;
        return (actions & ~(longitudinal | lateral | vertical)) == 0
            && (actions & longitudinal) != longitudinal && (actions & lateral) != lateral
            && (actions & (JUMP | DESCEND)) != (JUMP | DESCEND);
    }

    private static boolean finite(Vec3 value) {
        return value != null && Double.isFinite(value.x()) && Double.isFinite(value.y())
            && Double.isFinite(value.z());
    }

    private static void header(Revision owner, long sequence, int step) {
        if (owner == null || owner.identity() == 0 || owner.revision() == 0 || sequence <= 0
            || step <= 0 || step > MAXIMUM_STEPS) {
            throw new IllegalArgumentException("Invalid input message header");
        }
    }

    private static ByteBuffer writeHeader(int length, Revision owner, long sequence, int step) {
        return ByteBuffer.allocate(length).putLong(owner.identity()).putLong(owner.revision())
            .putLong(sequence).putInt(step);
    }

    private static ByteBuffer read(byte[] bytes, int expectedLength) {
        if (bytes.length != expectedLength) {
            throw new IllegalArgumentException("Invalid input message length");
        }
        return ByteBuffer.wrap(bytes);
    }

    private static Revision readOwner(ByteBuffer input) {
        return new Revision(input.getLong(), input.getLong());
    }

}
