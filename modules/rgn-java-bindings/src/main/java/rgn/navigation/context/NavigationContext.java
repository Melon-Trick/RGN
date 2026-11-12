// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.context;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.Objects;
import rgn.internal.runtime.context.NativeNavigationContext;
import rgn.internal.runtime.NativeLibrary;
import rgn.navigation.ground.GroundHost.Sampler;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.search.SearchRegistry;
import rgn.navigation.search.IncrementalRegistry;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.Revision;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.source.MovementSource;
import rgn.support.Status;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.volume.VolumeGeometry;

/** Captured C++ navigation setup. Close plans, requests, then this context on its owner thread. */
public interface NavigationContext extends AutoCloseable {
    record GeometryLimits(long temporaryBytes, long retainedBytes, long cells) {
        public GeometryLimits {
            if (temporaryBytes < 0 || retainedBytes < 0 || cells < 0)
                throw new IllegalArgumentException("Negative geometry limit");
        }
    }
    record VolumeSource(long bytes, long scratchBytes, long proposalsPerState) {
        public VolumeSource {
            if (bytes < 0 || scratchBytes < 0 || proposalsPerState < 0)
                throw new IllegalArgumentException("Negative source limit");
        }
    }
    /** Inputs are borrowed synchronously during context creation. */
    record Ground(Revision revision, Mesh mesh, GroundSource source, GeometryLimits limits) {
        public Ground {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(mesh);
            Objects.requireNonNull(source);
            Objects.requireNonNull(limits);
        }
    }
    record Volume(Revision revision, Domain domain, List<Variant> variants, VolumeSource source,
                  GeometryLimits limits) {
        public Volume {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(domain);
            Objects.requireNonNull(variants);
            Objects.requireNonNull(source);
            Objects.requireNonNull(limits);
        }
    }
    /** A physical topology and its immutable model directory. The native context shares models;
     * the original catalogue may close after capture. HostMovementModel instances remain
     * caller-owned and must stay alive/open until every native dependent has retired. */
    record Source(MovementSource topology, MovementCatalogue models, long initial, long terminal,
                  MovementSource.Limits callbacks) {
        public Source {
            Objects.requireNonNull(topology);
            Objects.requireNonNull(models);
            Objects.requireNonNull(callbacks);
        }
    }
    /** Native capture, setup work/input, and Java wire payload have separate caps. */
    record Limits(long maximumChoices, long maximumDurations, long maximumVariants,
                  long maximumBytes, long work, long inputBytes, long maximumWireBytes) {
        public Limits {
            if (maximumChoices < 0 || maximumDurations < 0 || maximumVariants < 0 ||
                maximumBytes < 0 || work < 0 || inputBytes < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative context limit");
        }
    }
    record Report(Status status, long work, long captureWork, long wireBytes, long residentBytes,
                  long peakBytes, long quotaControlBytes, long geometryRetainedBytes,
                  long geometryControlBytes, long transportControlBytes) {}
    final class CreationException extends IllegalStateException {
        private final Report report;
        public CreationException(Report report, Throwable cause) {
            super("RGN context: " + report.status(), cause);
            this.report = report;
        }
        public Report report() { return report; }
    }
    /** Load the canonical compiled library once for this class loader. */
    static void load(Path library) throws IOException { NativeLibrary.load(library); }
    /** Sampler remains borrowed until this context and all its dependents are closed. */
    static NavigationContext ground(Ground setup, Sampler sampler, Limits limits) {
        return NativeNavigationContext.ground(setup, sampler, limits);
    }
    /** Registry and sampler remain retained by this context and its dependents.
     * Close plans/requests/context before closing the selected registry. */
    static NavigationContext ground(Ground setup, Sampler sampler, Limits limits,
                                    SearchRegistry search) {
        return NativeNavigationContext.ground(setup, sampler, limits,
                                              Objects.requireNonNull(search));
    }
    /** Classifier is consumed synchronously; no classification callback is retained. */
    static NavigationContext volume(Volume setup, Classifier classifier, Limits limits) {
        return NativeNavigationContext.volume(setup, classifier, limits);
    }
    /** Classifier is synchronous; the selected registry remains retained. */
    static NavigationContext volume(Volume setup, Classifier classifier, Limits limits,
                                    SearchRegistry search) {
        return NativeNavigationContext.volume(setup, classifier, limits,
                                              Objects.requireNonNull(search));
    }
    /** Native shared source composition. No limit of two transfers; roles remain profile-selected. */
    static NavigationContext composition(NavigationSourceComposition setup, Limits limits) {
        return NativeNavigationContext.composition(setup, limits);
    }
    /** The same registry serves every selected domain; profiles retain strategy values only. */
    static NavigationContext composition(NavigationSourceComposition setup, Limits limits,
                                         SearchRegistry search) {
        return NativeNavigationContext.composition(setup, limits, Objects.requireNonNull(search));
    }
    /** Separate static/repair registries, retained by native dependents. Null in
     * either role explicitly selects the integrated registry for that role. */
    static NavigationContext ground(Ground setup, Sampler sampler, Limits limits,
                                    SearchRegistry search, IncrementalRegistry repair) {
        return NativeNavigationContext.ground(setup, sampler, limits, search, repair);
    }
    static NavigationContext volume(Volume setup, Classifier classifier, Limits limits,
                                    SearchRegistry search, IncrementalRegistry repair) {
        return NativeNavigationContext.volume(setup, classifier, limits, search, repair);
    }
    /** Capture an existing immutable mesh. No triangles are copied or rebuilt.
     * The sampler remains borrowed; closing the mesh facade does not close this context. */
    static NavigationContext ground(GroundMesh mesh, GroundSource source, Sampler sampler,
                                    Limits limits) {
        return ground(mesh, source, sampler, limits, null, null);
    }
    static NavigationContext ground(GroundMesh mesh, GroundSource source, Sampler sampler,
                                    Limits limits, SearchRegistry search,
                                    IncrementalRegistry repair) {
        return NativeNavigationContext.ground(mesh, source, sampler, limits, search, repair);
    }
    /** Capture an existing volume with context-owned source/variant configuration.
     * No classifier is called; the volume facade may close after capture. */
    static NavigationContext volume(VolumeGeometry volume, List<Variant> variants,
                                    VolumeSource source, Limits limits) {
        return volume(volume, variants, source, limits, null, null);
    }
    static NavigationContext volume(VolumeGeometry volume, List<Variant> variants,
                                    VolumeSource source, Limits limits, SearchRegistry search,
                                    IncrementalRegistry repair) {
        return NativeNavigationContext.volume(volume, variants, source, limits, search, repair);
    }
    static NavigationContext composition(NavigationSourceComposition setup, Limits limits,
                                         SearchRegistry search, IncrementalRegistry repair) {
        return NativeNavigationContext.composition(setup, limits, search, repair);
    }
    /** Source callbacks are retained through accepted context/dependent destruction. */
    static NavigationContext source(Source setup, Limits limits) {
        return NativeNavigationContext.source(setup, limits, null, null);
    }
    static NavigationContext source(Source setup, Limits limits, SearchRegistry search) {
        return NativeNavigationContext.source(setup, limits, Objects.requireNonNull(search), null);
    }
    /** Null in either registry role explicitly selects its integrated implementation. */
    static NavigationContext source(Source setup, Limits limits, SearchRegistry search,
                                    IncrementalRegistry repair) {
        return NativeNavigationContext.source(setup, limits, search, repair);
    }
    Report report();
    AgentPlanRequest agent(long body, AgentPlanRequest.Limits limits);
    void close();
}
