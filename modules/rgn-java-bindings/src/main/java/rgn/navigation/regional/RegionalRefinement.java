// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Vec3;
import rgn.movement.CubicMovement;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.NavigationPlan;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Explicit physical grant for one step of a regional guide. */
public record RegionalRefinement(
    Revision world, Revision window, Vec3 gravity, Settings settings, Limits limits)
    implements RegionalRefinementInput {
    public record Settings(SearchStrategy strategy, double positionError, double velocityError,
        double timeError, double maximumStep) {}

    public record Limits(long work, long maximumLookupBytes, long maximumTransferBytes,
        long maximumLoadBytes, long searchStates, long queueEntries, long searchBytes,
        long pathBytes, long checkBytes, long sequencePhases, long sequenceScratchBytes,
        long sequenceBytes, long samplingBytes) {
        public Limits {
            if (work < 0 || maximumLookupBytes < 0 || maximumTransferBytes < 0
                || maximumLoadBytes < 0 || searchStates < 0 || queueEntries < 0 || searchBytes < 0
                || pathBytes < 0 || checkBytes < 0 || sequencePhases < 0 || sequenceScratchBytes < 0
                || sequenceBytes < 0 || samplingBytes < 0) {
                throw new IllegalArgumentException(
                    "Regional refinement limits must be nonnegative");
            }
        }
    }

    @Override
    public WindowLimits windowLimits() {
        return new WindowLimits(limits.work(), limits.maximumLookupBytes(),
            limits.maximumTransferBytes(), limits.maximumLoadBytes());
    }

    public record WindowLimits(long work, long maximumLookupBytes, long maximumTransferBytes,
                               long maximumLoadBytes) {
        public WindowLimits {
            if (work < 0 || maximumLookupBytes < 0 || maximumTransferBytes < 0 || maximumLoadBytes < 0)
                throw new IllegalArgumentException("Regional window limits must be nonnegative");
        }
    }

    /** The terminal captures the resolved profile and the selected physical search registry.
     * The guide uses its own strategy. Profiled providers resolve models against the profile. */
    public record Profiled(Revision world, Revision window, Vec3 gravity, NavigationProfile profile,
                           WindowLimits windowLimits, Optional<SearchRegistry> searchRegistry)
        implements RegionalRefinementInput {
        public Profiled(Revision world, Revision window, Vec3 gravity, NavigationProfile profile,
                        WindowLimits windowLimits) {
            this(world, window, gravity, profile, windowLimits, Optional.empty());
        }
        public Profiled {
            Objects.requireNonNull(world);
            Objects.requireNonNull(window);
            Objects.requireNonNull(gravity);
            Objects.requireNonNull(profile);
            Objects.requireNonNull(windowLimits);
            Objects.requireNonNull(searchRegistry);
        }
        public Profiled withSearchRegistry(SearchRegistry registry) {
            return new Profiled(world, window, gravity, profile, windowLimits,
                                Optional.of(registry));
        }
    }

    public record Node(State state, long firstEdge, long edgeCount) {}
    public record Edge(long target, CubicMovement movement) {}
    public record Region(
        Revision revision, Bounds bounds, List<Node> nodes, List<Edge> edges, boolean complete) {}
    public record Load(Status status, Region region, long work) {}
    /** Select a connector from the resolved profile and one of its declared durations. */
    public record CatalogueConnector(RegionalMovementReference movement, double duration) {
        public CatalogueConnector {
            Objects.requireNonNull(movement);
            if (!Double.isFinite(duration) || duration <= 0)
                throw new IllegalArgumentException(
                    "Regional connector duration must be finite and positive");
        }
    }
    /** A connector is required off anchor and when validating a newer world. */
    public record Departure(MovementExecution previous, Observation observation,
                            Optional<CubicMovement> connector,
                            Optional<CatalogueConnector> catalogueConnector) {
        public Departure(MovementExecution previous, Observation observation,
                         Optional<CubicMovement> connector) {
            this(previous, observation, connector, Optional.empty());
        }
        public Departure {
            Objects.requireNonNull(previous);
            Objects.requireNonNull(observation);
            Objects.requireNonNull(connector);
            Objects.requireNonNull(catalogueConnector);
            if (connector.isPresent() && catalogueConnector.isPresent())
                throw new IllegalArgumentException("Select a single regional connector");
        }
        public static Departure selected(MovementExecution previous, Observation observation,
                                         RegionalMovementReference movement, double duration) {
            return new Departure(previous, observation, Optional.empty(),
                                 Optional.of(new CatalogueConnector(movement, duration)));
        }
    }

    @FunctionalInterface
    public interface Provider {
        /** READY lends a complete, stable view of the selected revision until the next load or return. */
        Load load(Revision region, long transferBytes, long availableWork);
    }

    /** A captured host source, its model directory and its placement in the common world.
     * A domain may be supplied per region. Its absence inherits a fixed provider domain if present. */
    public record SourceRegion(MovementSource source, MovementCatalogue models, Bounds bounds,
                               Vec3 translation, Optional<PlacementRotation> rotation,
                               long maximumScratchBytes, MovementSource.Limits callbacks,
                               Optional<Domain> domain) {
        public SourceRegion(MovementSource source, MovementCatalogue models, Bounds bounds,
                            Vec3 translation, Optional<PlacementRotation> rotation,
                            long maximumScratchBytes, MovementSource.Limits callbacks) {
            this(source, models, bounds, translation, rotation, maximumScratchBytes, callbacks,
                 Optional.empty());
        }

        public SourceRegion {
            Objects.requireNonNull(source);
            Objects.requireNonNull(models);
            Objects.requireNonNull(bounds);
            Objects.requireNonNull(translation);
            Objects.requireNonNull(rotation);
            Objects.requireNonNull(callbacks);
            Objects.requireNonNull(domain);
            if (maximumScratchBytes < 0)
                throw new IllegalArgumentException("Negative source scratch limit");
        }
    }

    public record SourceLoad(Status status, Optional<SourceRegion> region) {
        public SourceLoad {
            Objects.requireNonNull(status);
            Objects.requireNonNull(region);
        }
    }

    @FunctionalInterface
    public interface SourceProvider {
        /** Promises that all supplied regions belong to this domain.
         * Used for admission before calling the host. Conflicting region tags are invalid. */
        record InDomain(Domain domain, SourceProvider provider) implements SourceProvider {
            public InDomain {
                Objects.requireNonNull(domain);
                Objects.requireNonNull(provider);
                if (provider instanceof InDomain)
                    throw new IllegalArgumentException("Select one fixed source domain");
            }

            @Override
            public SourceLoad load(Revision region, QueryContext context) {
                return provider.load(region, context);
            }
        }

        /** {@code READY} supplies a source with the requested revision. Keep the catalogue open until
         * refinement returns and hosted models alive until dependent plans retire.
         * The borrowed acquisition scratch shares the physical work and load quotas.
         * The transfer cap bounds the fixed native descriptor and acquisition scratch.
         * A latched resource refusal is reported before validation of a returned descriptor.
         * Exceptions thrown by the host are preserved as callback failures. */
        SourceLoad load(Revision region, QueryContext context);
    }

    /** Source whose catalogue indices identify keys and expected model revisions.
     * An explicit profile selection supplies the actual models, distances and durations. */
    @FunctionalInterface
    public interface ProfiledSourceProvider extends SourceProvider {}

    /** Closing the result releases the ordinary native plan. finalStep describes only the guide.
     * Lookup work counts caching and resolving the selected regional step. For a repair view
     * it is already included in the plan's shared work grant. */
    public record Result(NavigationPlan plan, boolean finalStep, long detailResidentBytes,
        long detailPeakBytes, long lookupWork) implements AutoCloseable {
        @Override
        public void close() {
            plan.close();
        }
    }
}
