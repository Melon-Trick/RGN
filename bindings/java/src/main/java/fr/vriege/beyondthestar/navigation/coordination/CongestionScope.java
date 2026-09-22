package fr.vriege.beyondthestar.navigation.coordination;
/** Spatial identity used to reject stale congestion snapshots. */
public enum CongestionScope {
    /** One exact provider publication. */
    PROVIDER,
    /** Fixed world spanning providers; the host must advance its stamp on every world/frame mutation. */
    WORLD
}
