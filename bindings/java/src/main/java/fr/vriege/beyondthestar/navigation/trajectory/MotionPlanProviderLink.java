package fr.vriege.beyondthestar.navigation.trajectory;

/**
 * Identity of a selected link inside a provider, independent of the registered-transition namespace.
 * Endpoints and physical guidance are carried by the enclosing {@link MotionPlanAction}.
 * @param domain provider domain
 * @param source immutable build identity
 * @param reference selected link cell reference, scoped to source
 */
public record MotionPlanProviderLink(long domain, long source, long reference) {}
