package fr.vriege.beyondthestar.navigation.avoidance;

/** Controller snapshot phase used by native preparation. */
public enum AvoidanceIntentCaptureStart {
    /** The host has already observed its controller and prepared its command. */
    PREPARED_COMMAND,
    /** Observe the private controller snapshot once before preparing the forecast. */
    CONTROLLER_OBSERVATION
}
