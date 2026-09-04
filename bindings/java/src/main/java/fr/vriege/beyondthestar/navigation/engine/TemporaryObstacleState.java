package fr.vriege.beyondthestar.navigation.engine;

/** Result of the native stationary-obstacle lifecycle. */
public enum TemporaryObstacleState {
    /** Obstacle is absent or disabled. */
    ABSENT,
    /** Obstacle is still moving or has not remained stationary long enough. */
    OBSERVING,
    /** Obstacle is represented in native navigation. */
    INTEGRATED;

    static TemporaryObstacleState fromNative(int value) {
        return value >= 0 && value < values().length ? values()[value] : ABSENT;
    }
}
