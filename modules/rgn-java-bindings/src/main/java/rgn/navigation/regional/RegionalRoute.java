// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.navigation.regional.BoundRegionalRoute;
import rgn.internal.jni.navigation.regional.NativeRegionalWorld;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.CubicMovement;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalRefinement.Departure;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Owner-thread search and lookup of an abstract, revisable regional itinerary. */
public interface RegionalRoute extends AutoCloseable {
    public record
        Limits(long work, long maximumStates, long maximumQueuedEntries, long maximumSearchBytes,
            long maximumEdgesPerExpansion, long maximumEdgeBytes, long maximumPathBytes) {
        public Limits {
            if (work < 0 || maximumStates < 0 || maximumQueuedEntries < 0 || maximumSearchBytes < 0
                || maximumEdgesPerExpansion < 0 || maximumEdgeBytes < 0 || maximumPathBytes < 0) {
                throw new IllegalArgumentException("Regional route limits must be nonnegative");
            }
        }
    }

    public sealed interface Request permits Input, RegisteredInput {
        Revision topology();
        long start();
        long goal();
        long body();
        boolean complete();
        Limits limits();
    }
    public record Input(Revision topology, long start, long goal, long body,
                        SearchStrategy strategy, boolean complete, Limits limits)
        implements Request {}

    /** Named static search for the abstract guide. Key conversion spends guide work
     * and retains at most `maximumKeyBytes` of UTF-8 payload until the route closes. */
    public record
        RegisteredInput(Revision topology, long start, long goal, long body, String strategyKey,
                        long maximumKeyBytes, boolean complete, Limits limits) implements Request {
        public RegisteredInput {
            Objects.requireNonNull(strategyKey);
            if (maximumKeyBytes < 0)
                throw new IllegalArgumentException("Negative strategy key limit");
        }
    }
    public record Edge(long target, long action, double cost, int priority) {}
    public record Anchor(Revision region, long local) {}
    public record Port(long departure, long arrival, CubicMovement movement) {}
    public record CataloguePort(long departure, long arrival, RegionalMovementReference movement,
                                double duration) {
        public CataloguePort {
            Objects.requireNonNull(movement);
            if (!Double.isFinite(duration) || duration <= 0)
                throw new IllegalArgumentException("Invalid regional port duration");
        }
    }
    public record PortInfo(long departure, long arrival, Revision model, double duration) {}
    public record Evaluation(Status status, double heuristic, long work) {}
    public record Expansion(Status status, List<Edge> edges, long work) {}
    public record AnchorLookup(Status status, Anchor anchor, long work) {}
    public record PortLookup(Status status, Optional<Port> port,
                             Optional<CataloguePort> cataloguePort, long work) {
        public PortLookup(Status status, Optional<Port> port, long work) {
            this(status, port, Optional.empty(), work);
        }
        public PortLookup {
            Objects.requireNonNull(status);
            Objects.requireNonNull(port);
            if (Objects.requireNonNull(cataloguePort).isPresent() && port.isPresent())
                throw new IllegalArgumentException(
                    "Regional port declarations and references are exclusive");
        }
        public static PortLookup selected(CataloguePort port, long work) {
            return new PortLookup(Status.READY, Optional.empty(), Optional.of(port), work);
        }
    }
    public record Report(Status status, Revision topology, long pathSteps, long work,
        long sourceCalls, long expansions, long peakSearchBytes, double cost) {}
    public record PathStep(long state, OptionalLong action) {}
    public record PathCopy(Status status, Report route, List<PathStep> path) {}
    public record Step(Anchor initial, Anchor terminal, Revision window, Optional<PortInfo> port) {}
    public record Resolution(Status status, Report route, Optional<Step> step) {}
    public record
        RepairSettings(Revision query, Revision configuration, RegionalRefinementInput physical,
                       long maximumExclusions, long maximumExclusionBytes, RepairLimits limits) {
        public RepairSettings(Revision query, Revision configuration,
                              RegionalRefinementInput physical, long maximumExclusions,
                              long maximumExclusionBytes) {
            this(query, configuration, physical, maximumExclusions, maximumExclusionBytes,
                 RepairLimits.noAdditionalLimits());
        }
        public RepairSettings {
            Objects.requireNonNull(limits);
            if (maximumExclusions < 0 || maximumExclusionBytes < 0) {
                throw new IllegalArgumentException("Regional exclusion limits must be nonnegative");
            }
        }
        /** Capture the effective navigation revision from the supplied profile.
         * Works with or without a movement catalogue. */
        public static RepairSettings forProfile(Revision query,
                                                RegionalRefinement.Profiled physical,
                                                long maximumExclusions, long maximumExclusionBytes,
                                                RepairLimits limits) {
            return new RepairSettings(query, NativeRegionalWorld.configurationRevision(physical),
                                      physical, maximumExclusions, maximumExclusionBytes, limits);
        }
        public static RepairSettings forProfile(Revision query,
                                                RegionalRefinement.Profiled physical,
                                                long maximumExclusions,
                                                long maximumExclusionBytes) {
            return forProfile(query, physical, maximumExclusions, maximumExclusionBytes,
                              RepairLimits.noAdditionalLimits());
        }
    }
    /** Additional bounds for each repair attempt. The physical window and world
     * retain their own load and aggregate caps. Fixed controls and the callback
     * descriptor are separate from plan payload, host and JVM allocations. */
    public record RepairLimits(long maximumPlanBytes, long maximumPlanControlBytes,
                               long maximumProviderControlBytes, long maximumCallbackBytes) {
        public RepairLimits {
            if (maximumPlanBytes < 0 || maximumPlanControlBytes < 0 ||
                maximumProviderControlBytes < 0 || maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative regional repair limit");
        }
        private static RepairLimits noAdditionalLimits() {
            return new RepairLimits(Long.MAX_VALUE, Long.MAX_VALUE, Long.MAX_VALUE, Long.MAX_VALUE);
        }
    }
    public record RepairControls(long planControlBytes, long providerControlBytes,
                                 long callbackDescriptorBytes) {}
    public record RepairUpdate(Status status, Report guide) {}

    public interface Host {
        Evaluation evaluate(long state, long availableWork);
        /** READY promises every outgoing edge fits and is present. */
        Expansion expand(long state, long capacity, long availableWork);
        AnchorLookup anchor(long state, long availableWork);
        /** READY with an empty port denotes a valid step within one region. */
        PortLookup port(long from, long target, long action, long availableWork);
    }

    public static RegionalRoute open(Path library, Input input, Host host) throws IOException {
        NativeLibrary.load(library);
        return open(input, host);
    }

    /** Open using the RGN library already loaded by a planner. */
    public static RegionalRoute open(Input input, Host host) {
        return BoundRegionalRoute.open(input, host);
    }

    /** The guide retains the selected registry until it closes. */
    public static RegionalRoute open(RegisteredInput input, Host host, SearchRegistry search) {
        return BoundRegionalRoute.open(input, host, search);
    }

    /** Physical attempts and search use the same cumulative grant from input. */
    public static RegionalRoute openRepair(
        Input input, Host host, RepairSettings settings, RegionalWorld world) {
        return BoundRegionalRoute.openRepair(input, host, settings, world);
    }

    /** Fixed native costs for one repair attempt with the RGN library loaded. */
    public static RepairControls repairControls() { return NativeRegionalWorld.repairControls(); }

    /** Select the abstract guide's strategy independently of physical refinement. */
    public static RegionalRoute openRepair(RegisteredInput input, Host host,
                                           RepairSettings settings, RegionalWorld world,
                                           SearchRegistry search) {
        return BoundRegionalRoute.openRepair(input, host, settings, world, search);
    }

    /** Restart explicitly under the current view, adopting any published topology revision. */
    public RepairUpdate restartRepair(long start);

    /** Adopt the published topology in the repair view and clear its exclusions.
     * The old path remains stale until an explicit restart. Uses the existing guide grant. */
    public RepairUpdate refreshRepair();

    /** Submit a failed plan as evidence. Only complete native search exhaustion can exclude an arc. */
    public RepairUpdate exclude(NavigationPlan failed);

    public Report report();

    public Report advance(long expansions);

    public PathCopy copyPath();

    /** Copy up to {@code maximumSteps} from the zero-based offset of the found path.
     * The byte cap covers the native path records represented by this page. The guide
     * retains its own path cap and charges materialization once, then each copied row. */
    public PathCopy copyPathPage(long offset, int maximumSteps, long maximumBytes);

    public Resolution resolve(long index, Revision window, long maximumLookupBytes);

    /** Resolve a direct guide step against the supplied profile's movement selection.
     * This shares the guide's work and lookup limits, without loading regions or
     * validating physical motion. Repair guides use their captured profile via resolve. */
    public Resolution resolveSelected(long index, Revision window, long maximumLookupBytes,
                                      NavigationProfile profile);

    /** Prepare a physical plan for one guide step, with a separately granted work budget. */
    public RegionalRefinement.Result refine(long index, RegionalRefinementInput input,
        RegionalRefinement.Provider provider, MovementValidator world);

    /** Windows prepared in the same world may transfer under a single execution authority. */
    public RegionalRefinement.Result refineInWorld(long index, RegionalRefinementInput input,
        RegionalRefinement.Provider provider, RegionalWorld world);

    /**
     * Capture a host source for one step. A single-domain profile requires a matching
     * {@link RegionalRefinement.SourceProvider.InDomain} before guide lookup or acquisition.
     * A profiled provider uses the selected models and limits of the routing profile.
     */
    public RegionalRefinement.Result refineSource(long index, RegionalRefinementInput input,
                                                  RegionalRefinement.SourceProvider provider,
                                                  RegionalWorld world);

    /** Resume from a confirmed stop using a host movement source for the first step. */
    public RegionalRefinement.Result
    refineSourceFromStop(RegionalRefinementInput input, RegionalRefinement.SourceProvider provider,
                         RegionalWorld world, Departure departure);

    /** Refine the first step of a new guide from the previous confirmed stop. */
    public RegionalRefinement.Result refineFromStop(RegionalRefinementInput input,
        RegionalRefinement.Provider provider, RegionalWorld world, Departure departure);

    /** Build local Ground and Volume sources directly from the provider's geometry. */
    public RegionalRefinement.Result refineGeometry(long index, RegionalRefinementInput input,
        RegionalGeometry.Provider provider, RegionalWorld world);

    /** Refine the first native Ground or Volume step from the previous confirmed stop. */
    public RegionalRefinement.Result refineGeometryFromStop(RegionalRefinementInput input,
        RegionalGeometry.Provider provider, RegionalWorld world, Departure departure);

    /** Prepare a declared step and retain native failure evidence in its plan handle. */
    public RegionalRefinement.Result refineRepair(
        long index, Revision window, RegionalRefinement.Provider provider);

    /** Prepare a native Ground or Volume step under the repair view's fixed settings. */
    public RegionalRefinement.Result refineRepairGeometry(
        long index, Revision window, RegionalGeometry.Provider provider);

    /** Prepare a host source under the repair view's captured routing policy and cumulative grant. */
    public RegionalRefinement.Result refineRepairSource(long index, Revision window,
                                                        RegionalRefinement.SourceProvider provider);

    /** Resume from a confirmed stop at the guide's selected first anchor.
     * The captured repair view supplies the world, profile and cumulative grant. */
    public RegionalRefinement.Result refineRepairFromStop(long anchor, Revision window,
                                                          RegionalRefinement.Provider provider,
                                                          Departure departure);

    /** Resume a Ground or Volume repair step under the same captured view. */
    public RegionalRefinement.Result
    refineRepairGeometryFromStop(long anchor, Revision window, RegionalGeometry.Provider provider,
                                 Departure departure);

    /** Resume a host source under the repair view's captured world and work grant. */
    public RegionalRefinement.Result
    refineRepairSourceFromStop(long anchor, Revision window,
                               RegionalRefinement.SourceProvider provider, Departure departure);

    public Status publishRevision(Revision topology);

    public void close();
}
