package fr.vriege.rgn.navigation.coordination.arrival;

import fr.vriege.rgn.geometry.Vec3;
import java.util.Objects;

/** One member of the complete immutable request snapshot, including completed members.
 * @param position observed world origin
 * @param velocity observed velocity, required to be exactly zero
 * @param acceleration observed acceleration, required to be exactly zero
 * @param requestedRegion original user arrival region, never a generated subset
 * @param executionTolerance unchanged execution precision
 * @param pending whether this member requires a new generated endpoint
 * @param allowRetarget explicit owner grant; obligatory routes/actions must remain denied */
public record RestedArrivalParticipant(
        Vec3 position,
        Vec3 velocity,
        Vec3 acceleration,
        ArrivalSubset requestedRegion,
        float executionTolerance,
        boolean pending,
        boolean allowRetarget) {
    /** Captures values only; geometric validation remains native. */
    public RestedArrivalParticipant {
        Objects.requireNonNull(position);
        Objects.requireNonNull(velocity);
        Objects.requireNonNull(acceleration);
        Objects.requireNonNull(requestedRegion);
    }
}
