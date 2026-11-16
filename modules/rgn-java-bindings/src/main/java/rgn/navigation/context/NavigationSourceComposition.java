// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.context;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.context.NativeComposition;
import rgn.movement.State;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.geometry.PlacementRotation;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.geometry.volume.VolumeGeometry;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.volume.VolumeRequest;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.navigation.context.NavigationContext.GeometryLimits;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.support.Revision;
import rgn.support.Status;

/** Inputs borrowed through context creation; the C++ capture owns its tables afterwards.
 * Geometry and policies remain separate from the profile and its explicit movement selection. */
public record
    NavigationSourceComposition(Optional<Ground> ground, Optional<Volume> volume, List<Port> ports,
                                List<Transfer> transfers, Domain initialDomain,
                                Domain terminalDomain, Limits limits) {
    public NavigationSourceComposition {
        Objects.requireNonNull(ground);
        Objects.requireNonNull(volume);
        Objects.requireNonNull(ports);
        Objects.requireNonNull(transfers);
        Objects.requireNonNull(initialDomain);
        Objects.requireNonNull(terminalDomain);
        Objects.requireNonNull(limits);
    }
    public enum SelectionMode { STATIC, REPAIR }
    /** One work grant for descriptor conversion and selection. Input bytes cap native staging;
     * the composition's scratch limit separately caps the selector. */
    public record SelectionBudget(long work, long inputBytes) {
        public SelectionBudget {
            if (work < 0 || inputBytes < 0)
                throw new IllegalArgumentException("Negative source selection budget");
        }
    }
    public record SelectionCheck(Status status, long work) {}

    /** Check endpoints' domain permissions, movement roles and transfer choices against an open
     * RGN profile. The result includes consumed work, including on refusal. REPAIR selects the
     * profile's repair configuration and returns UNSUPPORTED when none is configured.
     * Geometry, host sampling and physical admission are checked by the later opening.
     * Use the profile's owning thread and keep it open for the duration of this call. */
    public SelectionCheck checkSelection(NavigationProfile profile, SelectionMode mode,
                                         SelectionBudget budget) {
        return NativeComposition.checkSelection(this, profile, mode, budget);
    }

    public enum Domain { GROUND, VOLUME }
    public sealed interface GroundGeometry permits GroundBuild, GroundResource {}
    public record GroundBuild(Revision revision, Mesh mesh, GeometryLimits limits)
        implements GroundGeometry {
        public GroundBuild {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(mesh);
            Objects.requireNonNull(limits);
        }
    }
    public record GroundResource(GroundMesh mesh) implements GroundGeometry {
        public GroundResource { Objects.requireNonNull(mesh); }
    }
    public sealed interface VolumeGeometryInput permits VolumeBuild, VolumeResource {}
    public record VolumeBuild(Revision revision, VolumeRequest.Domain domain, GeometryLimits limits,
                              Classifier classifier) implements VolumeGeometryInput {
        public VolumeBuild {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(domain);
            Objects.requireNonNull(limits);
            Objects.requireNonNull(classifier);
        }
    }
    public record VolumeResource(VolumeGeometry volume) implements VolumeGeometryInput {
        public VolumeResource { Objects.requireNonNull(volume); }
    }
    public record
        Ground(GroundGeometry geometry, GroundSource source, GroundSamplingProvider sampling,
               GroundSamplingProvider.Limits samplingLimits, List<String> movements) {
        public Ground {
            Objects.requireNonNull(geometry);
            Objects.requireNonNull(source);
            Objects.requireNonNull(sampling);
            Objects.requireNonNull(samplingLimits);
            Objects.requireNonNull(movements);
        }
        public Ground(NavigationContext.Ground setup, GroundSamplingProvider sampling,
                      GroundSamplingProvider.Limits samplingLimits, List<String> movements) {
            this(new GroundBuild(setup.revision(), setup.mesh(), setup.limits()), setup.source(),
                 sampling, samplingLimits, movements);
        }
    }
    public record
        Volume(VolumeGeometryInput geometry, List<Variant> variants, VolumeSource source,
               Vec3 translation, List<String> movements, Optional<PlacementRotation> frame) {
        public Volume {
            Objects.requireNonNull(geometry);
            Objects.requireNonNull(variants);
            Objects.requireNonNull(source);
            Objects.requireNonNull(translation);
            Objects.requireNonNull(movements);
            Objects.requireNonNull(frame);
        }
        public Volume(NavigationContext.Volume setup, Classifier classifier, List<String> movements,
                      Optional<PlacementRotation> frame) {
            this(new VolumeBuild(setup.revision(), setup.domain(), setup.limits(), classifier),
                 setup.variants(), setup.source(), setup.domain().origin(), movements, frame);
        }
    }
    /** Ground state is common/world space; Volume state is local to its declared frame. */
    public record Port(Domain domain, State state) {
        public Port {
            Objects.requireNonNull(domain);
            Objects.requireNonNull(state);
        }
    }
    /** Directed cross-domain edge. Indices refer to the declared port order. */
    public record Transfer(long from, long target, String movement, double duration) {
        public Transfer { Objects.requireNonNull(movement); }
    }
    public record
        Limits(long maximumPorts, long maximumTransfers, long maximumMovementKeys,
               long maximumKeyBytes, long maximumRetainedBytes, long maximumScratchBytes) {
        public Limits {
            if (maximumPorts < 0 || maximumTransfers < 0 || maximumMovementKeys < 0 ||
                maximumKeyBytes < 0 || maximumRetainedBytes < 0 || maximumScratchBytes < 0)
                throw new IllegalArgumentException("Negative composition limit");
        }
    }
    /** Immutable opening counters, excluding geometry, foreign host storage and standard controls. */
    public record Statistics(long work, long ports, long transfers, long retainedBytes,
                             long peakRetainedBytes, long peakScratchBytes) {}
    /** Required count and qualified source, including on insufficient capacity. Zero token on
     * refusal before a source is available. No IDs are written unless status is READY. */
    public record PortCopy(Status status, Revision source, long ports) {}
}
