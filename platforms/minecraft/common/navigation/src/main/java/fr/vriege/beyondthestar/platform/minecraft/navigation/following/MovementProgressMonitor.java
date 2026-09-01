package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

/** Stateful, allocation-free progress watchdog for one assigned route. */
final class MovementProgressMonitor {
    private final float minimumProgressDistance;
    private final float timeoutSeconds;
    private float bestRemainingDistance = Float.POSITIVE_INFINITY;
    private float secondsWithoutProgress;
    private long lastPathPointIndex;

    MovementProgressMonitor(float minimumProgressDistance, float timeoutSeconds) {
        this.minimumProgressDistance = minimumProgressDistance;
        this.timeoutSeconds = timeoutSeconds;
    }

    boolean observe(float remainingDistance, long pathPointIndex, float deltaSeconds) {
        boolean waypointAdvanced = pathPointIndex > lastPathPointIndex;
        boolean distanceImproved = remainingDistance <= bestRemainingDistance - minimumProgressDistance;
        if (waypointAdvanced || distanceImproved || !Float.isFinite(bestRemainingDistance)) {
            bestRemainingDistance = remainingDistance;
            lastPathPointIndex = pathPointIndex;
            secondsWithoutProgress = 0.0F;
            return false;
        }
        secondsWithoutProgress += deltaSeconds;
        return secondsWithoutProgress >= timeoutSeconds;
    }

    void reset() {
        bestRemainingDistance = Float.POSITIVE_INFINITY;
        secondsWithoutProgress = 0.0F;
        lastPathPointIndex = 0L;
    }
}
