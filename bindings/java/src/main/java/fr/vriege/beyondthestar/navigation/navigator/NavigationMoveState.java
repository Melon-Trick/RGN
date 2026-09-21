package fr.vriege.beyondthestar.navigation.navigator;
/** Native navigator lifecycle identities. */
public enum NavigationMoveState {
    /** idle. */
    IDLE,
    /** awaiting path. */
    AWAITING_PATH,
    /** moving. */
    MOVING,
    /** holding. */
    HOLDING,
    /** succeeded. */
    SUCCEEDED,
    /** failed. */
    FAILED,
    /** cancelled. */
    CANCELLED;
}
