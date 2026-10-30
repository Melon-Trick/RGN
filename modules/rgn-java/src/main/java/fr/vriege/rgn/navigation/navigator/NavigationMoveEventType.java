package fr.vriege.rgn.navigation.navigator;
/** Native navigator lifecycle identities. */
public enum NavigationMoveEventType {
    /** requested. */
    REQUESTED,
    /** path ready. */
    PATH_READY,
    /** replanning. */
    REPLANNING,
    /** destination reached. */
    DESTINATION_REACHED,
    /** completed. */
    COMPLETED,
    /** failed. */
    FAILED,
    /** cancelled. */
    CANCELLED;
}
