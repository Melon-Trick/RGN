package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

/** One digital Minecraft movement chord expressed as forward/backward and right/left axes. */
public record MovementKeyChord(int forward, int strafe) {
    public MovementKeyChord {
        requireDigitalAxis(forward, "forward");
        requireDigitalAxis(strafe, "strafe");
    }

    public static MovementKeyChord idle() {
        return new MovementKeyChord(0, 0);
    }

    public boolean active() {
        return forward != 0 || strafe != 0;
    }

    private static void requireDigitalAxis(int value, String name) {
        if (value < -1 || value > 1) {
            throw new IllegalArgumentException(name + " must be -1, 0 or 1");
        }
    }
}
