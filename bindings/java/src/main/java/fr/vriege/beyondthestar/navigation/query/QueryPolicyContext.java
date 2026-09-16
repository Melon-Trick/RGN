package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.Vec3;

/** Immutable spatial callback data. References are opaque local identifiers, zero when unavailable.
 * @param domain provider domain
 * @param source provider source
 * @param revision source generation
 * @param referenceFrame caller frame, zero for world
 * @param frameRevision frame generation
 * @param from directed segment origin
 * @param to directed segment destination
 * @param fromReference local origin identity
 * @param toReference local destination identity
 * @param operation requested operation
 * @param defaultValue backend value before the callback
 */
public record QueryPolicyContext(
        long domain,
        long source,
        long revision,
        long referenceFrame,
        long frameRevision,
        Vec3 from,
        Vec3 to,
        long fromReference,
        long toReference,
        QueryPolicyOperation operation,
        float defaultValue) {}
