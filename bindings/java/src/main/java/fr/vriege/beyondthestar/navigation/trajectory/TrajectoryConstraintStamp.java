package fr.vriege.beyondthestar.navigation.trajectory;

/**
 * Identity of the immutable data and policy submitted to native trajectory fitting.
 * Equality compares the whole identity; a stamp alone is not proof of successful certification.
 * @param domain navigation domain identifier (including application-defined domains)
 * @param source identity of the constraint's source snapshot
 * @param revision domain-specific revision or policy stamp, NOT necessarily a live-world revision
 */
public record TrajectoryConstraintStamp(long domain, long source, long revision) {}
