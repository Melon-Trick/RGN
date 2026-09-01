package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

/** Keeps a jump request alive across event/input ordering until takeoff or a short timeout. */
final class JumpCommandLatch {
    private static final double TAKEOFF_TIMEOUT_SECONDS = 0.35;

    private boolean awaitingTakeoff;
    private double elapsedSeconds;

    boolean update(boolean requested, boolean onGround, double deltaSeconds) {
        if (requested && onGround) {
            awaitingTakeoff = true;
            elapsedSeconds = 0.0;
        }
        if (!awaitingTakeoff) {
            return false;
        }
        if (!onGround) {
            reset();
            return false;
        }
        elapsedSeconds += deltaSeconds;
        if (elapsedSeconds > TAKEOFF_TIMEOUT_SECONDS) {
            reset();
            return false;
        }
        return true;
    }

    void reset() {
        awaitingTakeoff = false;
        elapsedSeconds = 0.0;
    }
}
