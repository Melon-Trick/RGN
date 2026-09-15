package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;
import java.util.Objects;
import java.util.function.Consumer;

/** Fluent advanced path for adding one semantic link; ordinary adjacent regions connect automatically. */
public final class NavigationLinkBuilder implements NavigationLinkSetup {
    private final NavigationLinks links;
    private final NavigationRegion from;
    private final NavigationRegion to;
    private Vec3 entry;
    private Vec3 exit;
    private long action;
    private float traversalCost;
    private boolean bidirectional = true;
    private boolean enabled = true;
    private long userData;
    private NavigationLinkConstraint constraint = NavigationLinkConstraint.unconstrained();
    private TrajectoryConstraint collision;
    private float collisionRadius;

    NavigationLinkBuilder(NavigationLinks links, NavigationRegion from, NavigationRegion to) {
        this.links = Objects.requireNonNull(links, "links");
        this.from = Objects.requireNonNull(from, "from");
        this.to = Objects.requireNonNull(to, "to");
    }

    /**
     * Defines provider-valid entry and exit points for this exceptional/manual connection.
     *
     * @param selectedEntry point contained by the source region
     * @param selectedExit point contained by the destination region
     * @return this builder
     */
    public NavigationLinkBuilder at(Vec3 selectedEntry, Vec3 selectedExit) {
        entry = Objects.requireNonNull(selectedEntry, "entry");
        exit = Objects.requireNonNull(selectedExit, "exit");
        return this;
    }

    /**
     * Attaches a stable application action name such as a door interaction or teleport.
     *
     * @param stableName non-empty stable action name
     * @return this builder
     */
    public NavigationLinkBuilder action(String stableName) {
        action = NavigationActions.identifier(stableName);
        return this;
    }

    /**
     * Attaches an already serialized stable action identifier; zero means a topology-only link.
     *
     * @param stableIdentifier serialized native action identifier
     * @return this builder
     */
    public NavigationLinkBuilder action(long stableIdentifier) {
        action = stableIdentifier;
        return this;
    }

    /**
     * Sets the nonnegative high-level routing cost.
     *
     * @param selectedCost traversal cost
     * @return this builder
     */
    public NavigationLinkBuilder traversalCost(float selectedCost) {
        traversalCost = selectedCost;
        return this;
    }

    /**
     * Selects whether the engine also creates the reverse traversal.
     *
     * @param selectedBidirectional bidirectional state
     * @return this builder
     */
    public NavigationLinkBuilder bidirectional(boolean selectedBidirectional) {
        bidirectional = selectedBidirectional;
        return this;
    }

    /**
     * Selects whether planners may use the link immediately.
     *
     * @param selectedEnabled enabled state
     * @return this builder
     */
    public NavigationLinkBuilder enabled(boolean selectedEnabled) {
        enabled = selectedEnabled;
        return this;
    }

    /**
     * Attaches opaque host metadata.
     *
     * @param selectedUserData application-owned value
     * @return this builder
     */
    public NavigationLinkBuilder userData(long selectedUserData) {
        userData = selectedUserData;
        return this;
    }

    /**
     * Selects a ballistic, guided or unconstrained traversal envelope.
     *
     * @param selectedConstraint validated constraint
     * @return this builder
     */
    public NavigationLinkBuilder constraint(NavigationLinkConstraint selectedConstraint) {
        constraint = Objects.requireNonNull(selectedConstraint, "constraint");
        return this;
    }

    /** Configures the physical traversal envelope; this does not simulate a body.
     * @param configure synchronous envelope configuration
     * @return this connection configuration
     */
    public NavigationLinkBuilder physics(Consumer<NavigationLinkPhysics> configure) {
        NavigationLinkPhysics setup = new NavigationLinkPhysics().settings(constraint);
        Objects.requireNonNull(configure, "configure").accept(setup);
        constraint = setup.snapshot();
        return this;
    }

    /** Requests native whole-rail certification, currently supported for guided links only.
     * The snapshot is borrowed for publication; callbacks are not retained by the engine.
     * @param snapshot complete world collision snapshot
     * @param radius spherical clearance
     * @return this connection configuration
     */
    public NavigationLinkBuilder collision(TrajectoryConstraint snapshot, float radius) {
        collision = Objects.requireNonNull(snapshot, "snapshot");
        collisionRadius = radius;
        return this;
    }

    /**
     * Validates and returns the immutable descriptor without mutating the engine.
     *
     * @return immutable connection descriptor
     */
    public NavigationLink build() {
        if (entry == null || exit == null) {
            throw new IllegalStateException(
                    "manual links require entry and exit points; adjacent regions link automatically");
        }
        return new NavigationLink(
                from, to, entry, exit, action, traversalCost, bidirectional, enabled, userData, constraint);
    }

    /**
     * Adds the built link to the owning engine and returns its stable native identifier.
     *
     * @return nonzero native transition identifier
     */
    public long add() {
        NavigationLink descriptor = build();
        return collision == null ? links.add(descriptor) : links.addGuided(descriptor, collision, collisionRadius);
    }
}
