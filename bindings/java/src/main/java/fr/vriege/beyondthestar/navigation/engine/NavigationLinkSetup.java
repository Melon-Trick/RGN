package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;
import java.util.function.Consumer;

/** Configuration-only view passed to Engine.connect; it exposes no publication/build method. */
public interface NavigationLinkSetup {
    /** Sets provider-valid endpoints.
     * @param entry source point
     * @param exit destination point
     * @return this configuration
     */
    NavigationLinkSetup at(Vec3 entry, Vec3 exit);

    /** Sets an application-defined action name.
     * @param name stable action name
     * @return this configuration
     */
    NavigationLinkSetup action(String name);

    /** Sets a serialized action identity.
     * @param identity stable action identifier
     * @return this configuration
     */
    NavigationLinkSetup action(long identity);

    /** Sets the nonnegative traversal cost.
     * @param value routing cost
     * @return this configuration
     */
    NavigationLinkSetup traversalCost(float value);

    /** Selects reverse traversal.
     * @param value whether to publish both directions
     * @return this configuration
     */
    NavigationLinkSetup bidirectional(boolean value);

    /** Selects initial availability.
     * @param value whether the link is enabled
     * @return this configuration
     */
    NavigationLinkSetup enabled(boolean value);

    /** Attaches opaque host metadata.
     * @param value host metadata
     * @return this configuration
     */
    NavigationLinkSetup userData(long value);

    /** Selects an existing immutable motion envelope.
     * @param value complete envelope
     * @return this configuration
     */
    NavigationLinkSetup constraint(NavigationLinkConstraint value);

    /** Configures the motion envelope locally.
     * @param configure synchronous envelope callback
     * @return this configuration
     */
    NavigationLinkSetup physics(Consumer<NavigationLinkPhysics> configure);

    /** Requests native swept-sphere validation for a guided connection.
     * @param snapshot borrowed world collision snapshot
     * @param radius spherical clearance
     * @return this configuration
     */
    NavigationLinkSetup collision(TrajectoryConstraint snapshot, float radius);
}
