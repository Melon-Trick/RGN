// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.minecraft.transport;

import java.nio.ByteBuffer;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Vec3;

/** Fixed-width messages for the opt-in local player probe. */
public final class PlayerWire {
    public static final String NAMESPACE = "rgn";
    public static final String ORDER_PATH = "player_order_v3";
    public static final String APPLIED_PATH = "player_applied_v4";
    public static final String REVOKE_PATH = "player_revoke_v1";
    public static final String ORDER_CHANNEL = NAMESPACE + ":" + ORDER_PATH;
    public static final String APPLIED_CHANNEL = NAMESPACE + ":" + APPLIED_PATH;
    public static final String REVOKE_CHANNEL = NAMESPACE + ":" + REVOKE_PATH;
    public static final int FORWARD = 1;
    public static final int BACKWARD = 2;
    public static final int LEFT = 4;
    public static final int RIGHT = 8;
    public static final int JUMP = 16;
    public static final int ORDER_BYTES = 72;
    public static final int APPLIED_BYTES = 88;
    public static final int REVOKE_BYTES = 24;
    public static final int MAXIMUM_STEPS = 128;

    private PlayerWire() {}

    public record Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw, float pitch,
                        int jumpStep, int driveSteps, boolean release) {
        public Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw) {
            this(owner, sequence, steps, direction, yaw, 0, 0);
        }

        public Order(Revision owner, long sequence, int steps, Vec3 direction, float yaw, float pitch, int jumpStep) {
            this(owner, sequence, steps, direction, yaw, pitch, jumpStep, steps, false);
        }

        public Order {
            header(owner, sequence, steps);
            if (direction == null || !Double.isFinite(direction.x()) || direction.y() != 0
                || !Double.isFinite(direction.z()) || !Float.isFinite(yaw)
                || !Float.isFinite(pitch) || Math.abs(pitch) > 90 || jumpStep < 0
                || driveSteps < jumpStep || driveSteps > steps || (release && driveSteps == steps)) {
                throw new IllegalArgumentException("Invalid player order");
            }
        }

        public boolean jumpsAt(int step) { return jumpStep != 0 && jumpStep == step; }
        public boolean drivesAt(int step) { return step <= driveSteps; }
    }

    /** An input application on the client. The server still has to observe the body. */
    public record Applied(Revision owner, long sequence, int step, long tick, int actions,
                          Vec3 velocity, Vec3 displacement) {
        public Applied {
            header(owner, sequence, step);
            if (tick <= 0 || !validActions(actions) || !finite(velocity) || !finite(displacement)) {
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
            .putInt(order.driveSteps()).putInt(order.release() ? 1 : 0).array();
    }

    public static byte[] encode(Applied applied) {
        return writeHeader(APPLIED_BYTES, applied.owner(), applied.sequence(), applied.step())
            .putLong(applied.tick()).putInt(applied.actions()).putDouble(applied.velocity().x())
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
        return new Order(readOwner(input), input.getLong(), input.getInt(),
            new Vec3(input.getDouble(), input.getDouble(), input.getDouble()), input.getFloat(),
            input.getFloat(), input.getInt(), input.getInt(), readRelease(input));
    }

    public static Applied applied(byte[] bytes) {
        var input = read(bytes, APPLIED_BYTES);
        return new Applied(readOwner(input), input.getLong(), input.getInt(), input.getLong(),
            input.getInt(), new Vec3(input.getDouble(), input.getDouble(), input.getDouble()),
            new Vec3(input.getDouble(), input.getDouble(), input.getDouble()));
    }

    public static Revoke revoke(byte[] bytes) {
        var input = read(bytes, REVOKE_BYTES);
        return new Revoke(readOwner(input), input.getLong());
    }

    public static int actions(boolean forward, boolean backward, boolean left, boolean right, boolean jump) {
        return (forward ? FORWARD : 0) | (backward ? BACKWARD : 0)
            | (left ? LEFT : 0) | (right ? RIGHT : 0) | (jump ? JUMP : 0);
    }

    private static boolean validActions(int actions) {
        int longitudinal = FORWARD | BACKWARD;
        int lateral = LEFT | RIGHT;
        return (actions & ~(longitudinal | lateral | JUMP)) == 0
            && (actions & longitudinal) != longitudinal && (actions & lateral) != lateral;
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

    private static boolean readRelease(ByteBuffer input) {
        int release = input.getInt();
        if (release != 0 && release != 1) {
            throw new IllegalArgumentException("Invalid player release flag");
        }
        return release != 0;
    }
}
