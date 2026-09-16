package fr.vriege.beyondthestar.navigation.query;
/** Stable native callback operation identities. */
public enum QueryPolicyOperation {
    /** Accept or reject a directed segment. */
    FILTER,
    /** Replace the backend traversal cost for a directed graph edge. */
    TRAVERSAL_COST,
    /** Replace the lower-bound estimate to the goal; must be admissible for optimal A*. */
    HEURISTIC
}
